//---
//	config: Implementation and graphical settings of the library
//---

#ifndef TEX_CONFIG
#define TEX_CONFIG

//---
//	Implementation settings
//---

/* Size of the parser's buffers; longer texts are split */
#define TEX_PARSER_BUFSIZE 32

/* Maximum nesting of groups, fractions, etc. Protects the 16 kB stack of the
   fx-CG 50 */
#define TEX_PARSER_DEPTH 16

/* Color of unknown commands */
#define TEX_ERROR_COLOR TEX_FX(1, 0xf800)

/* Maximum number of nested left/right pairs */
#define TEX_LEFTRIGHT_DEPTH 16

/* Maximum number of command arguments allowed by the library (each node has
   exactly this number of children; memory usage is better if this is small) */
#define TEX_NODE_MAX_CHILDREN 2

/* Switch to change parameters on fx-9860G / fx-CG 50. */
#if defined(TEX_PLATFORM_FX9860G)
#define TEX_FX(fx, cg) (fx)
#else
#define TEX_FX(fx, cg) (cg)
#endif

//---
//	Graphical settings
//	A few quirks that can be adjusted to your needs.
//---

/* Spacing: between layout elements, letters, and width of space character */
#define TEX_LAYOUT_SPACING 1
// #define TEX_LETTER_SPACING 1
// #define TEX_WORD_SPACING 6

/* Thickness and horizontal margin of fraction bars */
#define TEX_FRACTION_BAR_THICKNESS 1
#define TEX_FRACTION_MARGIN 2
/* Vertical spacing between fraction bar and operands */
#define TEX_FRACTION_SPACING TEX_LAYOUT_SPACING

/* Vertical placement of subscripts and superscripts (relative to object) when
   there is either only the subscript or only the superscript */
#define TEX_SUBSCRIPT_EXCL_ELEVATION TEX_FX(3, 5)
#define TEX_SUPERSCRIPT_EXCL_DEPTH TEX_FX(3, 5)
/* Vertical placement of subscripts and superscripts when there's both */
#define TEX_SUBSCRIPT_SHARED_ELEVATION TEX_FX(3, 3)
#define TEX_SUPERSCRIPT_SHARED_DEPTH TEX_FX(3, 3)
/* Horizontal spacing between object and subscripts and superscripts */
#define TEX_SUBSCRIPT_SPACING TEX_LAYOUT_SPACING
#define TEX_SUPERSCRIPT_SPACING TEX_LAYOUT_SPACING
/* Vertical spacing between objects and sub/superscripts in display mode */
#define TEX_DISPLAY_SPACING TEX_LAYOUT_SPACING

/* Align the center of the resizable brackets with the baseline */
#define TEX_LEFTRIGHT_ALIGNED 0
/* Make them extend symmetrically around baseline */
#define TEX_LEFTRIGHT_SYMMETRICAL 0
/* Width of resizable "<" and ">" delimiters */
#define TEX_LEFTRIGHT_ANGLE_WIDTH 4

/* Whether to place bounds above and below integrals (display mode) */
#define TEX_INT_DISPLAY 0
/* Height of the integral symbol */
#define TEX_INT_HEIGHT 21

/* Length of arrow extensions from the tip of a vector */
#define TEX_VEC_ARROW_LENGTH 2
/* Horizontal margin around vector */
#define TEX_VEC_MARGIN 0
/* Extra height between argument and vector */
#define TEX_VEC_SPACING TEX_LAYOUT_SPACING

/* Make the vertical part of the square root symbol slanted at small heights */
#define TEX_SQRT_SLANTED 1
/* Maximum height consider small */
#define TEX_SQRT_SLANT_MAX 10
/* Horizontal size occupied by the slanted part */
#define TEX_SQRT_SLANT_LENGTH 2
/* Length of the top-right bar of square roots (0 to disable) */
#define TEX_SQRT_BAR_LENGTH 0
/* Length of tip starting at the bottom left of the square root */
#define TEX_SQRT_TIP_LENGTH 2
/* Margin around argument */
#define TEX_SQRT_MARGIN TEX_LAYOUT_SPACING

/* Spacing between rows and columns in matrices */
#define TEX_MATRIX_COL_SPACING 4
#define TEX_MATRIX_ROW_SPACING 4

#endif /* TEX_CONFIG */
