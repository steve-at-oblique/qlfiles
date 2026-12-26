;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_format.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Formats display strings in caller-owned buffers. Decimal and calendar
; conversion use the approach in QLbits' LS.
;==============================================================================

SECONDS_MINUTE  equ     60
SECONDS_HOUR    equ     60*SECONDS_MINUTE
SECONDS_DAY     equ     24*SECONDS_HOUR
SECONDS_YEAR    equ     365*SECONDS_DAY
QL_EPOCH_YEAR   equ     1961

;------------------------------------------------------------------------------
; format_name
; Input: A0 name bytes, A1 buffer; D0.W byte length, D1.W column allowance.
; Output: D0.W displayed byte count, A1 advanced. Modifies D0-D3, A0-A1
; and CCR. The allowance is at least three columns. Replace control bytes
; for display so console escapes cannot change the layout.
;------------------------------------------------------------------------------
format_name:
        move.w  d0,d2
        cmp.w   d1,d0
        bls.s   .fits
        move.w  d1,d0
        move.w  d1,d2
        subq.w  #3,d2
        moveq   #1,d1
        bra.s   .copy
.fits:
        moveq   #0,d1
.copy:
        tst.w   d2
        beq.s   .check_ellipsis
.next:
        move.b  (a0)+,d3
        cmpi.b  #' ',d3
        blo.s   .control
        cmpi.b  #$7f,d3
        bne.s   .put
.control:
        moveq   #'?',d3
.put:
        move.b  d3,(a1)+
        subq.w  #1,d2
        bne.s   .next
.check_ellipsis:
        tst.w   d1
        beq.s   .done
        move.b  #'.',(a1)+
        move.b  #'.',(a1)+
        move.b  #'.',(a1)+
.done:
        rts

;------------------------------------------------------------------------------
; format_uint
; Input: D0.L unsigned value, A1 buffer of at least ten writable bytes.
; Output: A1 points after the digits. Modifies D0-D3, A0-A1 and CCR.
; 68000 DIVU cannot produce the full quotient for a large 32-bit value.
; Subtract per decimal place so each digit takes at most nine iterations.
;------------------------------------------------------------------------------
format_uint:
        lea     decimal_places(pc),a0
        moveq   #8,d3
        moveq   #0,d2                          ; whether a digit has been written
.place:
        moveq   #'0',d1
.subtract:
        cmp.l   (a0),d0
        blo.s   .digit
        sub.l   (a0),d0
        addq.b  #1,d1
        bra.s   .subtract
.digit:
        addq.l  #4,a0
        cmpi.b  #'0',d1
        bne.s   .start
        tst.b   d2
        beq.s   .next
.start:
        st      d2
        move.b  d1,(a1)+
.next:
        dbra    d3,.place
        addi.b  #'0',d0
        move.b  d0,(a1)+
        rts

;------------------------------------------------------------------------------
; format_error_reason
; Input: D0.L error result. Output: A0 counted message, or zero if the
; caller should display the code. Modifies A0 and CCR, preserves the result.
;------------------------------------------------------------------------------
format_error_reason:
        lea     error_not_found(pc),a0
        cmpi.l  #ERR_FDNF,d0
        beq     .done
        lea     error_exists(pc),a0
        cmpi.l  #ERR_FEX,d0
        beq     .done
        lea     error_in_use(pc),a0
        cmpi.l  #ERR_FDIU,d0
        beq     .done
        lea     error_config_invalid(pc),a0
        cmpi.l  #CONFIG_INVALID,d0
        beq     .done
        lea     error_not_empty(pc),a0
        cmpi.l  #DELETE_NOT_EMPTY,d0
        beq.s   .done
        lea     error_favorite_changed(pc),a0
        cmpi.l  #FAVORITE_CHANGED,d0
        beq.s   .done
        lea     error_transfer_same(pc),a0
        cmpi.l  #TRANSFER_SAME,d0
        beq.s   .done
        lea     error_transfer_inside(pc),a0
        cmpi.l  #TRANSFER_INSIDE,d0
        beq.s   .done
        lea     error_transfer_type(pc),a0
        cmpi.l  #TRANSFER_TYPE,d0
        beq.s   .done
        lea     error_transfer_protected(pc),a0
        cmpi.l  #TRANSFER_PROTECTED,d0
        beq.s   .done
        lea     error_transfer_header(pc),a0
        cmpi.l  #TRANSFER_HEADER,d0
        beq.s   .done
        lea     error_transfer_path_limit(pc),a0
        cmpi.l  #TRANSFER_PATH_LIMIT,d0
        beq.s   .done
        lea     error_file_not_exec(pc),a0
        cmpi.l  #FILE_NOT_EXEC,d0
        beq.s   .done
        lea     apps_conflict(pc),a0
        cmpi.l  #RULE_CHANGED,d0
        beq.s   .done
        suba.l  a0,a0
.done:
        rts

;------------------------------------------------------------------------------
; format_error_number
; Input: D0.L error result, A0 counted prefix, A1 destination with room for
; the prefix and 11 bytes. Output: A1 after the signed error number.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
format_error_number:
        move.l  d0,-(sp)
        move.w  (a0)+,d0
        bsr     bytes_copy
        move.l  (sp)+,d0
        bpl     format_uint
        move.b  #'-',(a1)+
        neg.l   d0
        bra     format_uint

error_not_found:
        dc.w    .end-error_not_found-2
        dc.b    'Item not found.'
.end:
        even
error_exists:
        dc.w    .end-error_exists-2
        dc.b    'Name already exists or conflicts.'
.end:
        even
error_in_use:
        dc.w    .end-error_in_use-2
        dc.b    'File or device in use.'
.end:
        even
error_config_invalid:
        dc.w    .end-error_config_invalid-2
        dc.b    'Check JSON. Saving paused.'
.end:
        even
error_not_empty:
        dc.w    .end-error_not_empty-2
        dc.b    'Folder is not empty.'
.end:
        even
error_favorite_changed:
        dc.w    .end-error_favorite_changed-2
        dc.b    'Favorite changed in another window.'
.end:
        even
error_transfer_same:
        dc.w    .end-error_transfer_same-2
        dc.b    'Source and destination are the same.'
.end:
        even
error_transfer_inside:
        dc.w    .end-error_transfer_inside-2
        dc.b    'Destination is inside the source folder.'
.end:
        even
error_transfer_type:
        dc.w    .end-error_transfer_type-2
        dc.b    'A file and folder cannot replace each other.'
.end:
        even
error_transfer_protected:
        dc.w    .end-error_transfer_protected-2
        dc.b    'The clipboard settings directory is in use.'
.end:
        even
error_transfer_header:
        dc.w    .end-error_transfer_header-2
        dc.b    'Destination cannot preserve the file header.'
.end:
        even
error_transfer_path_limit:
        dc.w    .end-error_transfer_path_limit-2
        dc.b    'Destination path exceeds the 36-byte limit.'
.end:
        even

;------------------------------------------------------------------------------
; space_unit_name
; Input: D0.W SPACE_* index. Output: A0 counted unit name shared by the
; status bar and JSON codec. Modifies D0 and CCR.
;------------------------------------------------------------------------------
space_unit_name:
        lea     .names(pc),a0
        add.w   d0,d0
        adda.w  (a0,d0.w),a0
        rts
.names: dc.w    .sectors-.names,.kb-.names,.mb-.names,.gb-.names,.auto-.names
.sectors:
        dc.w    7
        dc.b    'sectors'
        even
.kb:    dc.w    2
        dc.b    'KB'
.mb:    dc.w    2
        dc.b    'MB'
.gb:    dc.w    2
        dc.b    'GB'
.auto:  dc.w    4
        dc.b    'auto'

;------------------------------------------------------------------------------
; format_space
; Input: A6 state with valid cached sector counts, A1 output buffer.
; Output: A1 after free/total and common unit. Modifies D0-D3, D6, A0-A1
; and CCR. Auto uses the largest binary unit that fits the total, down to KB.
;------------------------------------------------------------------------------
format_space:
        moveq   #0,d6
        move.b  SPACE_UNIT(a6),d6
        cmpi.b  #SPACE_AUTO,d6
        bne.s   .unit
        move.l  SECTORS_TOTAL(a6),d0
        moveq   #SPACE_GB,d6
        cmpi.l  #1<<21,d0
        bhs.s   .unit
        moveq   #SPACE_MB,d6
        cmpi.l  #1<<11,d0
        bhs.s   .unit
        moveq   #SPACE_KB,d6
.unit:
        move.w  d6,-(sp)
        lea     .shifts(pc),a0
        move.b  (a0,d6.w),d6
        move.l  SECTORS_FREE(a6),d0
        bsr.s   format_space_value
        move.b  #'/',(a1)+
        move.l  SECTORS_TOTAL(a6),d0
        bsr.s   format_space_value
        move.b  #' ',(a1)+
        move.w  (sp)+,d0
        bsr.s   space_unit_name
        move.w  (a0)+,d0
        bsr     bytes_copy
        cmpi.b  #SPACE_AUTO,SPACE_UNIT(a6)
        bne.s   .done
        lea     .automatic(pc),a0
        moveq   #.end-.automatic,d0
        bra     bytes_copy
.done:
        rts
.shifts:
        dc.b    0,1,11,21                      ; sectors per unit are powers of two
.automatic:
        dc.b    ' (Auto)'
.end:
        even

;------------------------------------------------------------------------------
; format_space_value
; Input: D0.L unsigned sectors, D6.W binary shift, A1 output buffer.
; Output: A1 after the rounded value. Modifies D0-D3, A0-A1 and CCR.
; Split off whole units first. Only the remainder is multiplied by 100,
; so even the largest GB fraction fits in 32 bits on the 68000.
;------------------------------------------------------------------------------
format_space_value:
        tst.w   d6
        beq     format_uint
        move.l  d0,d1
        lsr.l   d6,d0
        move.l  d0,d2
        lsl.l   d6,d2
        sub.l   d2,d1
        beq     format_uint
        move.l  d1,d2
        lsl.l   #2,d1
        add.l   d2,d1                          ; 5 times remainder
        move.l  d1,d2
        lsl.l   #2,d1
        add.l   d2,d1                          ; 25 times remainder
        lsl.l   #2,d1
        moveq   #1,d2
        lsl.l   d6,d2
        lsr.l   #1,d2
        add.l   d2,d1                          ; half a unit for nearest hundredth
        lsr.l   d6,d1
        beq     format_uint
        cmpi.w  #100,d1
        blo.s   .fraction
        addq.l  #1,d0
        bra     format_uint
.fraction:
        move.l  d1,-(sp)
        bsr     format_uint
        move.l  (sp)+,d0
        move.b  #'.',(a1)+
        bsr     format_two_digits
        cmpi.b  #'0',-1(a1)
        bne.s   .done
        subq.l  #1,a1
.done:
        rts

;------------------------------------------------------------------------------
; format_size
; Input: D0.L unsigned byte count, A1 buffer of at least 13 bytes.
; Output: A1 after the comma-separated number. Modifies D0-D3, A0-A1
; and CCR. Insert separators backwards after the shared decimal conversion.
;------------------------------------------------------------------------------
format_size:
        move.l  a1,-(sp)
        bsr     format_uint
        movea.l (sp)+,a0
        move.l  a1,d0
        sub.l   a0,d0
        cmpi.w  #3,d0
        bls.s   .done
        subq.w  #1,d0
        move.w  d0,d1
        divu    #3,d0
        movea.l a1,a0
        adda.w  d0,a1
        move.l  a1,-(sp)
        moveq   #2,d2
.copy:
        move.b  -(a0),-(a1)
        dbra    d2,.next
        tst.w   d1
        beq.s   .finish
        move.b  #',',-(a1)
        moveq   #2,d2
.next:
        dbra    d1,.copy
.finish:
        movea.l (sp)+,a1
.done:
        rts

;------------------------------------------------------------------------------
; format_date
; Input: D0.L nonzero QDOS timestamp (unsigned seconds from 1961-01-01).
; A1 buffer of ten bytes. Output: A1 after YYYY-MM-DD, D2.L seconds since
; midnight. Modifies D0-D3, A0-A1 and CCR. The timestamp ends before 2100, so the
; calendar's only exceptional century rule does not affect these dates.
;------------------------------------------------------------------------------
format_date:
        movem.l d4-d5,-(sp)
        move.l  d0,d4
        move.w  #QL_EPOCH_YEAR,d5
.year:
        move.l  #SECONDS_YEAR,d2
        move.w  d5,d3
        andi.w  #3,d3
        bne.s   .year_length
        addi.l  #SECONDS_DAY,d2
.year_length:
        cmp.l   d2,d4
        blo.s   .write_year
        sub.l   d2,d4
        addq.w  #1,d5
        bra.s   .year
.write_year:
        moveq   #0,d0
        move.w  d5,d0
        bsr     format_uint
        move.b  #'-',(a1)+
        andi.w  #3,d5
        lea     month_lengths(pc),a0
        moveq   #1,d0
.month:
        move.l  (a0)+,d2
        cmpi.w  #2,d0
        bne.s   .month_length
        tst.w   d5
        bne.s   .month_length
        addi.l  #SECONDS_DAY,d2
.month_length:
        cmp.l   d2,d4
        blo.s   .write_month
        sub.l   d2,d4
        addq.w  #1,d0
        bra.s   .month
.write_month:
        bsr.s   format_two_digits
        move.b  #'-',(a1)+
        moveq   #1,d0
.day:
        cmpi.l  #SECONDS_DAY,d4
        blo.s   .write_day
        subi.l  #SECONDS_DAY,d4
        addq.w  #1,d0
        bra.s   .day
.write_day:
        bsr.s   format_two_digits
        move.l  d4,d2
        movem.l (sp)+,d4-d5
        rts

;------------------------------------------------------------------------------
; format_timestamp
; Input: D0.L nonzero QDOS timestamp, A1 buffer of TIMESTAMP_WIDTH bytes.
; Output: A1 after YYYY-MM-DD HH:MM:SS. Modifies D0-D3, A0-A1 and CCR.
; Use the remainder from the calendar conversion for the time of day.
;------------------------------------------------------------------------------
format_timestamp:
        bsr     format_date
        move.b  #' ',(a1)+
        divu    #SECONDS_HOUR,d2
        moveq   #0,d0
        move.w  d2,d0
        bsr.s   format_two_digits
        move.b  #':',(a1)+
        clr.w   d2
        swap    d2
        divu    #SECONDS_MINUTE,d2
        moveq   #0,d0
        move.w  d2,d0
        bsr.s   format_two_digits
        move.b  #':',(a1)+
        swap    d2
        moveq   #0,d0
        move.w  d2,d0
        ; Format seconds with the same two-digit routine.

;------------------------------------------------------------------------------
; format_two_digits
; Input: D0.L 0..99, A1 writable buffer. Output: A1 advanced by two bytes.
; Modifies D0, A1 and CCR.
;------------------------------------------------------------------------------
format_two_digits:
        divu    #10,d0
        addi.b  #'0',d0
        move.b  d0,(a1)+
        swap    d0
        addi.b  #'0',d0
        move.b  d0,(a1)+
        rts

        even
decimal_places:
        dc.l    1000000000,100000000,10000000,1000000,100000
        dc.l    10000,1000,100,10
month_lengths:
        dc.l    31*SECONDS_DAY,28*SECONDS_DAY,31*SECONDS_DAY,30*SECONDS_DAY
        dc.l    31*SECONDS_DAY,30*SECONDS_DAY,31*SECONDS_DAY,31*SECONDS_DAY
        dc.l    30*SECONDS_DAY,31*SECONDS_DAY,30*SECONDS_DAY,31*SECONDS_DAY
