; zp.inc - include in any module that uses zero page variables

        .importzp ptr, gptr, tmp
        .importzp draw_ofs
        .importzp lx0, ly0, lx1, ly1
        .importzp l_dx, l_dy, l_err, l_sx, l_cnt, l_col, l_mask, l_y
        .importzp tcol, trow, sptr
        .importzp img, bl_n
