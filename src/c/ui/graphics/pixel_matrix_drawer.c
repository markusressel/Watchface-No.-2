#include "pixel_matrix_drawer.h"

// Visual macros to "draw" the pixels in the code
#define X 1
#define _ 0
// Helper Makros to keep the "X" vs "_" code notation while
// using bit-packing for in-memory representation (instead of a bool-matrix).
// This uses about 75% less memory.
#define ROW(a, b, c, d, e) ((a << 4) | (b << 3) | (c << 2) | (d << 1) | e)
#define MATRIX(r0, r1, r2, r3, r4) ((r0 << 20) | (r1 << 15) | (r2 << 10) | (r3 << 5) | r4)

// Struct to bundle a character's matrix and its width together
typedef struct {
    int width;
    // Bit-Packing to store the full 5x5 matrix in a single integer
    uint32_t pixels;
} Glyph;

// Default fallback character (Full 5x5 block)
static const Glyph s_default = {
    .width = 5, .pixels = MATRIX(
        ROW(X, X, X, X, X),
        ROW(X, X, X, X, X),
        ROW(X, X, X, X, X),
        ROW(X, X, X, X, X),
        ROW(X, X, X, X, X)
    )
};
// 1. All standard characters in a single lookup table
static const Glyph s_chars[128] = {
    ['.'] = {
        .width = 1, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(X, _, _, _, _)
        )
    },

    [','] = {
        .width = 1, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _)
        )
    },

    [':'] = {
        .width = 1, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(_, _, _, _, _)
        )
    },

    ['|'] = {
        .width = 3, .pixels = MATRIX(
            ROW(_, X, _, _, _),
            ROW(_, X, _, _, _),
            ROW(_, X, _, _, _),
            ROW(_, X, _, _, _),
            ROW(_, X, _, _, _)
        )
    },

    ['-'] = {
        .width = 5, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(X, X, X, X, X),
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _)
        )
    },

    [' '] = {
        .width = 1, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _)
        )
    },

    ['C'] = {
        .width = 5, .pixels = MATRIX(
            ROW(X, X, X, X, X),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, X, X, X, X)
        )
    },

    ['c'] = {
        .width = 5, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(X, X, X, X, X),
            ROW(X, _, _, _, _),
            ROW(X, X, X, X, X)
        )
    },

    ['M'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _)
        )
    },

    ['O'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _)
        )
    },

    ['o'] = {
        .width = 3, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(X, X, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _)
        )
    },

    ['I'] = {
        .width = 1, .pixels = MATRIX(
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _)
        )
    },

    ['i'] = {
        .width = 1, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _)
        )
    },

    ['D'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, _, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, _, _, _)
        )
    },

    ['T'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, X, _, _),
            ROW(_, X, _, _, _),
            ROW(_, X, _, _, _),
            ROW(_, X, _, _, _),
            ROW(_, X, _, _, _)
        )
    },

    ['H'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _)
        )
    },

    ['h'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, X, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _)
        )
    },

    ['F'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, X, _, _),
            ROW(X, _, _, _, _),
            ROW(X, X, X, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _)
        )
    },

    ['R'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _),
            ROW(X, X, _, _, _),
            ROW(X, _, X, _, _)
        )
    },

    ['r'] = {
        .width = 2, .pixels = MATRIX(
            ROW(_, _, X, _, _),
            ROW(_, _, _, _, _),
            ROW(X, X, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _)
        )
    },

    ['S'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, X, _, _),
            ROW(X, _, _, _, _),
            ROW(X, X, X, _, _),
            ROW(_, _, X, _, _),
            ROW(X, X, X, _, _)
        )
    },

    ['A'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _)
        )
    },

    ['a'] = {
        .width = 3, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(_, X, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _)
        )
    },

    ['U'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _)
        )
    },

    ['u'] = {
        .width = 3, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _)
        )
    },

    ['W'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _),
            ROW(X, _, X, _, _)
        )
    },

    ['E'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, X, _, _),
            ROW(X, _, _, _, _),
            ROW(X, X, X, _, _),
            ROW(X, _, _, _, _),
            ROW(X, X, X, _, _)
        )
    },

    ['e'] = {
        .width = 3, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(X, X, X, _, _),
            ROW(X, X, X, _, _),
            ROW(X, _, _, _, _),
            ROW(X, X, X, _, _)
        )
    },

    ['/'] = {
        .width = 3, .pixels = MATRIX(
            ROW(_, _, X, _, _),
            ROW(_, X, _, _, _),
            ROW(_, X, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _)
        )
    },

    ['B'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, _, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, _, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, _, _, _)
        )
    },

    ['G'] = {
        .width = 4, .pixels = MATRIX(
            ROW(X, X, X, X, _),
            ROW(X, _, _, _, _),
            ROW(X, _, X, X, _),
            ROW(X, _, _, X, _),
            ROW(X, X, X, X, _)
        )
    },

    ['J'] = {
        .width = 3, .pixels = MATRIX(
            ROW(_, _, X, _, _),
            ROW(_, _, X, _, _),
            ROW(_, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _)
        )
    },

    ['K'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, _, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _)
        )
    },

    ['L'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, X, X, _, _)
        )
    },

    ['N'] = {
        .width = 4, .pixels = MATRIX(
            ROW(X, _, _, X, _),
            ROW(X, X, _, X, _),
            ROW(X, _, X, X, _),
            ROW(X, _, _, X, _),
            ROW(X, _, _, X, _)
        )
    },

    ['P'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _)
        )
    },

    ['Q'] = {
        .width = 4, .pixels = MATRIX(
            ROW(X, X, X, X, _),
            ROW(X, _, _, X, _),
            ROW(X, _, _, X, _),
            ROW(X, _, X, X, _),
            ROW(X, X, X, X, _)
        )
    },

    ['V'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(_, X, _, _, _)
        )
    },

    ['X'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(_, X, _, _, _),
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _)
        )
    },

    ['Y'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, _, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _),
            ROW(_, X, _, _, _),
            ROW(_, X, _, _, _)
        )
    },

    ['Z'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, X, _, _),
            ROW(_, _, X, _, _),
            ROW(_, X, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, X, X, _, _)
        )
    },

    ['%'] = {
        .width = 5, .pixels = MATRIX(
            ROW(X, _, _, _, X),
            ROW(_, _, _, X, _),
            ROW(_, _, X, _, _),
            ROW(_, X, _, _, _),
            ROW(X, _, _, _, X)
        )
    },

    // Drawn as a degree sign, which is not part of ASCII
    ['*'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, X, _, _),
            ROW(X, _, X, _, _),
            ROW(X, X, X, _, _),
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _)
        )
    },

    ['+'] = {
        .width = 3, .pixels = MATRIX(
            ROW(_, _, _, _, _),
            ROW(_, X, _, _, _),
            ROW(X, X, X, _, _),
            ROW(_, X, _, _, _),
            ROW(_, _, _, _, _)
        )
    },

    ['\''] = {
        .width = 1, .pixels = MATRIX(
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(_, _, _, _, _)
        )
    },

    ['!'] = {
        .width = 1, .pixels = MATRIX(
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(_, _, _, _, _),
            ROW(X, _, _, _, _)
        )
    },

    ['?'] = {
        .width = 3, .pixels = MATRIX(
            ROW(X, X, X, _, _),
            ROW(_, _, X, _, _),
            ROW(_, X, X, _, _),
            ROW(_, _, _, _, _),
            ROW(_, X, _, _, _)
        )
    },

    ['('] = {
        .width = 2, .pixels = MATRIX(
            ROW(_, X, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(X, _, _, _, _),
            ROW(_, X, _, _, _)
        )
    },

    [')'] = {
        .width = 2, .pixels = MATRIX(
            ROW(X, _, _, _, _),
            ROW(_, X, _, _, _),
            ROW(_, X, _, _, _),
            ROW(_, X, _, _, _),
            ROW(X, _, _, _, _)
        )
    },

    ['$'] = {
        .width = 5, .pixels = MATRIX(
            ROW(_, X, X, X, X),
            ROW(X, _, X, _, _),
            ROW(_, X, X, X, _),
            ROW(_, _, X, _, X),
            ROW(X, X, X, X, _)
        )
    },

    ['&'] = {
        .width = 4, .pixels = MATRIX(
            ROW(_, X, _, _, _),
            ROW(X, _, X, _, _),
            ROW(_, X, _, _, _),
            ROW(X, _, X, X, _),
            ROW(_, X, X, X, _)
        )
    }
};

// 2. Separate lookup for numbers due to size variants
static const Glyph s_numbers[3][10] = {
    /* Size 3 */
    {
        {
            .width = 3, .pixels = MATRIX(
                ROW(X,X,X,_,_),
                ROW(X,_,X,_,_),
                ROW(X,_,X,_,_),
                ROW(X,_,X,_,_),
                ROW(X,X,X,_,_)
            ),
        },
        {
            .width = 2, .pixels = MATRIX(
                ROW(X,X,_,_,_),
                ROW(_,X,_,_,_),
                ROW(_,X,_,_,_),
                ROW(_,X,_,_,_),
                ROW(_,X,_,_,_)
            ),
        },
        {
            .width = 3, .pixels = MATRIX(
                ROW(X,X,X,_,_),
                ROW(_,_,X,_,_),
                ROW(X,X,X,_,_),
                ROW(X,_,_,_,_),
                ROW(X,X,X,_,_)
            ),
        },
        {
            .width = 3, .pixels = MATRIX(
                ROW(X,X,X,_,_),
                ROW(_,_,X,_,_),
                ROW(_,X,X,_,_),
                ROW(_,_,X,_,_),
                ROW(X,X,X,_,_)
            ),
        },
        {
            .width = 3, .pixels = MATRIX(
                ROW(X,_,X,_,_),
                ROW(X,_,X,_,_),
                ROW(X,X,X,_,_),
                ROW(_,_,X,_,_),
                ROW(_,_,X,_,_)
            ),
        },
        {
            .width = 3, .pixels = MATRIX(
                ROW(X,X,X,_,_),
                ROW(X,_,_,_,_),
                ROW(X,X,X,_,_),
                ROW(_,_,X,_,_),
                ROW(X,X,X,_,_)
            ),
        },
        {
            .width = 3, .pixels = MATRIX(
                ROW(X,X,X,_,_),
                ROW(X,_,_,_,_),
                ROW(X,X,X,_,_),
                ROW(X,_,X,_,_),
                ROW(X,X,X,_,_)
            ),
        },
        {
            .width = 3, .pixels = MATRIX(
                ROW(X,X,X,_,_),
                ROW(_,_,X,_,_),
                ROW(_,_,X,_,_),
                ROW(_,_,X,_,_),
                ROW(_,_,X,_,_)
            ),
        },
        {
            .width = 3, .pixels = MATRIX(
                ROW(X,X,X,_,_),
                ROW(X,_,X,_,_),
                ROW(X,X,X,_,_),
                ROW(X,_,X,_,_),
                ROW(X,X,X,_,_)
            ),
        },
        {
            .width = 3, .pixels = MATRIX(
                ROW(X,X,X,_,_),
                ROW(X,_,X,_,_),
                ROW(X,X,X,_,_),
                ROW(_,_,X,_,_),
                ROW(X,X,X,_,_)
            ),
        }
    },
    /* Size 4 */
    {
        {
            .width = 4, .pixels = MATRIX(
                ROW(X,X,X,X,_),
                ROW(X,_,_,X,_),
                ROW(X,_,_,X,_),
                ROW(X,_,_,X,_),
                ROW(X,X,X,X,_)
            ),
        },
        {
            .width = 2, .pixels = MATRIX(
                ROW(X,X,_,_,_),
                ROW(_,X,_,_,_),
                ROW(_,X,_,_,_),
                ROW(_,X,_,_,_),
                ROW(_,X,_,_,_)
            ),
        },
        {
            .width = 4, .pixels = MATRIX(
                ROW(X,X,X,X,_),
                ROW(_,_,_,X,_),
                ROW(X,X,X,X,_),
                ROW(X,_,_,_,_),
                ROW(X,X,X,X,_)
            ),
        },
        {
            .width = 4, .pixels = MATRIX(
                ROW(X,X,X,X,_),
                ROW(_,_,_,X,_),
                ROW(_,X,X,X,_),
                ROW(_,_,_,X,_),
                ROW(X,X,X,X,_)
            ),
        },
        {
            .width = 4, .pixels = MATRIX(
                ROW(X,_,_,X,_),
                ROW(X,_,_,X,_),
                ROW(X,X,X,X,_),
                ROW(_,_,_,X,_),
                ROW(_,_,_,X,_)
            ),
        },
        {
            .width = 4, .pixels = MATRIX(
                ROW(X,X,X,X,_),
                ROW(X,_,_,_,_),
                ROW(X,X,X,X,_),
                ROW(_,_,_,X,_),
                ROW(X,X,X,X,_)
            ),
        },
        {
            .width = 4, .pixels = MATRIX(
                ROW(X,X,X,X,_),
                ROW(X,_,_,_,_),
                ROW(X,X,X,X,_),
                ROW(X,_,_,X,_),
                ROW(X,X,X,X,_)
            ),
        },
        {
            .width = 4, .pixels = MATRIX(
                ROW(X,X,X,X,_),
                ROW(_,_,_,X,_),
                ROW(_,_,_,X,_),
                ROW(_,_,_,X,_),
                ROW(_,_,_,X,_)
            ),
        },
        {
            .width = 4, .pixels = MATRIX(
                ROW(X,X,X,X,_),
                ROW(X,_,_,X,_),
                ROW(X,X,X,X,_),
                ROW(X,_,_,X,_),
                ROW(X,X,X,X,_)
            ),
        },
        {
            .width = 4, .pixels = MATRIX(
                ROW(X,X,X,X,_),
                ROW(X,_,_,X,_),
                ROW(X,X,X,X,_),
                ROW(_,_,_,X,_),
                ROW(X,X,X,X,_)
            ),
        }
    },
    /* Size 5 */
    {
        {
            .width = 5, .pixels = MATRIX(
                ROW(X,X,X,X,X),
                ROW(X,_,_,_,X),
                ROW(X,_,_,_,X),
                ROW(X,_,_,_,X),
                ROW(X,X,X,X,X)
            ),
        },
        {
            .width = 2, .pixels = MATRIX(
                ROW(X,X,_,_,_),
                ROW(_,X,_,_,_),
                ROW(_,X,_,_,_),
                ROW(_,X,_,_,_),
                ROW(_,X,_,_,_)
            ),
        },
        {
            .width = 5, .pixels = MATRIX(
                ROW(X,X,X,X,X),
                ROW(_,_,_,_,X),
                ROW(X,X,X,X,X),
                ROW(X,_,_,_,_),
                ROW(X,X,X,X,X)
            ),
        },
        {
            .width = 5, .pixels = MATRIX(
                ROW(X,X,X,X,X),
                ROW(_,_,_,_,X),
                ROW(_,X,X,X,X),
                ROW(_,_,_,_,X),
                ROW(X,X,X,X,X)
            ),
        },
        {
            .width = 5, .pixels = MATRIX(
                ROW(X,_,_,_,X),
                ROW(X,_,_,_,X),
                ROW(X,X,X,X,X),
                ROW(_,_,_,_,X),
                ROW(_,_,_,_,X)
            ),
        },
        {
            .width = 5, .pixels = MATRIX(
                ROW(X,X,X,X,X),
                ROW(X,_,_,_,_),
                ROW(X,X,X,X,X),
                ROW(_,_,_,_,X),
                ROW(X,X,X,X,X)
            ),
        },
        {
            .width = 5, .pixels = MATRIX(
                ROW(X,X,X,X,X),
                ROW(X,_,_,_,_),
                ROW(X,X,X,X,X),
                ROW(X,_,_,_,X),
                ROW(X,X,X,X,X)
            ),
        },
        {
            .width = 5, .pixels = MATRIX(
                ROW(X,X,X,X,X),
                ROW(_, _, _, _, X),
                ROW(_, _, _, _, X),
                ROW(_, _, _, _, X),
                ROW(_, _, _, _, X)
            ),
        },
        {
            .width = 5, .pixels = MATRIX(
                ROW(X,X,X,X,X),
                ROW(X, _, _, _, X),
                ROW(X, X, X, X, X),
                ROW(X, _, _, _, X),
                ROW(X, X, X, X, X)
            ),
        },
        {
            .width = 5, .pixels = MATRIX(
                ROW(X,X,X,X,X),
                ROW(X, _, _, _, X),
                ROW(X, X, X, X, X),
                ROW(_, _, _, _, X),
                ROW(X, X, X, X, X)
            ),
        }
    }
};

static Glyph glyph_for_char(const char character, const int digit_size) {
    Glyph glyph;

    if (character >= '0' && character <= '9') {
        const int size_idx = (digit_size == 5) ? 2 : ((digit_size == 4) ? 1 : 0);
        glyph = s_numbers[size_idx][character - '0'];
    } else {
        // char can be signed or unsigned, depending on the platform
        const unsigned char index = (unsigned char) character;
        glyph = index < sizeof(s_chars) / sizeof(s_chars[0]) ? s_chars[index] : s_default;
    }

    if (glyph.width == 0) {
        glyph = s_default;
    }

    return glyph;
}

int pixel_matrix_drawer_char_width(const char character, const int digit_size) {
    if (!character) return 0;
    return glyph_for_char(character, digit_size).width;
}

int pixel_matrix_drawer_draw_char(
    GContext *ctx, const float start_x, const float start_y, const char character, const GColor color,
    float dot_width, float dot_height,
    float gap_size_horizontal, float gap_size_vertical,
    const bool align_right, const int digit_size,
    const DottedTextRenderingMode mode
) {
    if (!character) return 0;

    graphics_context_set_fill_color(ctx, color);

    Glyph glyph = glyph_for_char(character, digit_size);

    if (mode == DOTTED_TEXT_RENDERING_MODE_PIXEL_PERFECT) {
        dot_width = (float) ((int) (dot_width + 0.5f));
        dot_height = (float) ((int) (dot_height + 0.5f));
        // Dots without a size would be invisible
        if (dot_width < 1.0f) dot_width = 1.0f;
        if (dot_height < 1.0f) dot_height = 1.0f;
        gap_size_horizontal = (float) ((int) (gap_size_horizontal + 0.5f));
        gap_size_vertical = (float) ((int) (gap_size_vertical + 0.5f));
    }

    const float step_h = dot_width + gap_size_horizontal;
    const float step_v = dot_height + gap_size_vertical;

    for (int row = 0; row < 5; row++) {
        const float y_f = start_y + (float) row * step_v;
        const int y = (int) (y_f + 0.5f);
        const int h = (mode == DOTTED_TEXT_RENDERING_MODE_SUBPIXEL)
                          ? (int) (y_f + dot_height + 0.5f) - y
                          : (int) (dot_height + 0.5f);

        for (int col = 0; col < glyph.width; col++) {
            const int bit_index = 24 - (row * 5 + col);

            // Skip if pixel is false ('_')
            if (!((glyph.pixels >> bit_index) & 1)) {
                continue;
            }

            float x_offset = (float) col * step_h;
            if (align_right) {
                x_offset -= (glyph.width * dot_width + (glyph.width - 1) * gap_size_horizontal);
            }

            const float x_f = start_x + x_offset;
            const int x = (int) (x_f + 0.5f);
            const int w = (mode == DOTTED_TEXT_RENDERING_MODE_SUBPIXEL)
                              ? (int) (x_f + dot_width + 0.5f) - x
                              : (int) (dot_width + 0.5f);

            graphics_fill_rect(ctx, GRect(x, y, w, h), 0, GCornerNone);
        }
    }

    return glyph.width;
}

// Undefine the macros so they don't leak into other files
#undef X
#undef _
#undef MATRIX
#undef ROW
