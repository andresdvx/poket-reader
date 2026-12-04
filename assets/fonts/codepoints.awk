function range(first, last,    code) {
    for (code = first; code <= last; ++code) print code
}

BEGIN {
    range(32, 126)      # Basic Latin
    range(160, 591)     # Latin-1 and Latin Extended A and B
    range(768, 1279)    # Combining marks, Greek, and Cyrillic
    range(7680, 7935)   # Latin Extended Additional
    range(8192, 8303)   # General punctuation
    print 8364         # Euro
    print 65533        # Replacement character
}
