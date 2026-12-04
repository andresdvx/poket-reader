"""Generate small, original EPUB fixtures for the desktop tests."""

import base64
import struct
import sys
import zlib
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZIP_STORED, ZipFile, ZipInfo


CONTAINER = """<container xmlns="urn:oasis:names:tc:opendocument:xmlns:container"
 version="1.0"><rootfiles><rootfile full-path="OPS/package.opf"
 media-type="application/oebps-package+xml"/></rootfiles></container>"""
CHAPTER = """<html xmlns="http://www.w3.org/1999/xhtml"><head><title>Inicio</title></head>
<body><h1 id="inicio">Café &amp; té</h1>
<p>Una <strong>palabra</strong> <em>cursiva</em><br/>Otra línea
<img src="../art/cover.png" alt="Portada"/></p>
<script>ignored</script></body></html>"""
NAV = """<html xmlns="http://www.w3.org/1999/xhtml"
 xmlns:ops="http://www.idpf.org/2007/ops"><body><nav ops:type="toc">
 <ol><li><a href="text/un%20capítulo.xhtml#inicio"><span>Capítulo uno</span></a>
 <ol><li><a href="text/un%20capítulo.xhtml">Detalle</a></li></ol></li></ol>
 </nav></body></html>"""
NCX = """<ncx xmlns="http://www.daisy.org/z3986/2005/ncx/"><navMap>
<navPoint id="p1"><navLabel><text>Capítulo uno</text></navLabel>
<content src="../text/un%20capítulo.xhtml#inicio"/></navPoint></navMap></ncx>"""
PNG = base64.b64decode(
    "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8"
    "/x8AAwMCAO+k7xkAAAAASUVORK5CYII="
)

def sample_cover():
    def chunk(name, data):
        return (struct.pack(">I", len(data)) + name + data
                + struct.pack(">I", zlib.crc32(name + data)))

    width, height = 80, 112
    rows = bytearray()
    for y in range(height):
        rows.append(0)
        for x in range(width):
            if x < 12 or y < 16:
                color = (69, 82, 49)
            elif 25 <= x < 66 and (41 <= y < 46 or 52 <= y < 57):
                color = (135, 49, 32)
            else:
                color = (247, 241, 226)
            rows.extend(color)
    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows))
            + chunk(b"IEND", b""))


def write_book(path, version="3.0", failure=None, reader_sample=False):
    epub3 = version == "3.0"
    toc_item = (
        '<item id="toc" href="nav.xhtml" media-type="application/xhtml+xml" properties="nav"/>'
        if epub3 else
        '<item id="toc" href="navigation/toc.ncx" media-type="application/x-dtbncx+xml"/>'
    )
    cover_property = ' properties="cover-image"' if epub3 else ""
    cover_meta = "" if epub3 else '<meta name="cover" content="picture"/>'
    toc_attribute = "" if epub3 else ' toc="toc"'
    href = "%2e%2e/%2e%2e/outside.xhtml" if failure == "traversal" else "text/un%20capítulo.xhtml"
    second_item = '<item id="second" href="text/second.xhtml" media-type="application/xhtml+xml"/>'
    second_ref = '<itemref idref="second"/>'
    package = f"""<package xmlns="http://www.idpf.org/2007/opf" version="{version}"
 unique-identifier="selected"><metadata xmlns:dc="http://purl.org/dc/elements/1.1/">
 <dc:title>Café &amp; té</dc:title><dc:creator>Inés</dc:creator><dc:language>es</dc:language>
 <dc:identifier>unused</dc:identifier><dc:identifier id="selected">urn:test:1</dc:identifier>
 {cover_meta}</metadata><manifest>{toc_item}
 <item id="chapter" href="{href}" media-type="application/xhtml+xml"/>
 <item id="picture" href="art/cover.png" media-type="image/png"{cover_property}/>
 {second_item if reader_sample else ""}</manifest>
 <spine{toc_attribute}><itemref idref="chapter"/>{second_ref if reader_sample else ""}</spine>
 </package>"""
    with ZipFile(path, "w", ZIP_DEFLATED) as archive:
        def put(name, data, compression=ZIP_DEFLATED):
            archive.writestr(ZipInfo(name), data, compress_type=compression)

        put("mimetype", "application/epub+zip", ZIP_STORED)
        put("META-INF/container.xml", CONTAINER)
        put("OPS/package.opf", "<package>" if failure == "invalid-xml" else package)
        if failure == "encrypted":
            put("META-INF/encryption.xml", "<encryption/>")
        nav = NAV
        if reader_sample:
            nav = nav.replace("</ol></li></ol>", '</ol></li><li><a href="text/second.xhtml#inicio">Segundo capítulo</a></li></ol>')
        put("OPS/nav.xhtml" if epub3 else "OPS/navigation/toc.ncx", nav if epub3 else NCX)
        chapter = " " * (512 * 1024 + 1) if failure == "oversized" else CHAPTER
        if reader_sample:
            paragraphs = (
                "<p>La tarde se apagaba sobre las montañas. Inés guardó la carta "
                "y continuó por el sendero hasta que aparecieron las luces del pueblo.</p>"
            ) * 16
            chapter = chapter.replace("</body>", paragraphs + "</body>")
        put("OPS/text/un capítulo.xhtml", chapter)
        if reader_sample:
            second = "<html>" if failure == "bad-second" else CHAPTER.replace("Café &amp; té", "Capítulo dos")
            put("OPS/text/second.xhtml", second)
        put("OPS/art/cover.png", sample_cover() if reader_sample else PNG)


if __name__ == "__main__":
    output = Path(sys.argv[1])
    output.mkdir(parents=True, exist_ok=True)
    write_book(output / "epub3.epub")
    write_book(output / "epub2.epub", version="2.0")
    write_book(output / "reader.epub", reader_sample=True)
    write_book(output / "bad-second.epub", failure="bad-second", reader_sample=True)
    for case in ("traversal", "invalid-xml", "encrypted", "oversized"):
        write_book(output / f"{case}.epub", failure=case)
    (output / "bad-zip.epub").write_bytes(b"Not a ZIP archive")
