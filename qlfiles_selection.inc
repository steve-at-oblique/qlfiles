;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_selection.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; File-list selection and SMSQ/E keyboard matrix reads.
;==============================================================================

;------------------------------------------------------------------------------
; selection_click
; Input: A2 row, D4.L index plus one, D3.B KEYROW 7 modifiers, A6 state.
; Output: updated selection and anchor. Modifies D0-D3, A0-A1 and CCR.
; Shift extends from the anchor. Ctrl toggles the clicked row.
;------------------------------------------------------------------------------
selection_click:
        btst    #MOD_SHIFT,d3
        bne.s   .range
        btst    #MOD_CTRL,d3
        bne.s   .toggle
.single:
        bsr     selection_clear
        bra     selection_set_single
.toggle:
        move.l  d4,SELECT_ANCHOR(a6)
        tst.l   ROW_PICK(a2)
        beq.s   .add
        clr.l   ROW_PICK(a2)
        subq.l  #1,SELECT_COUNT(a6)
        bra.s   .redraw
.add:
        move.l  #1,ROW_PICK(a2)
        addq.l  #1,SELECT_COUNT(a6)
.redraw:
        st      DRAW_PENDING(a6)
        cmpi.l  #1,SELECT_COUNT(a6)
        bne.s   .done
        tst.l   ROW_PICK(a2)
        bgt     selection_store_name
        ; Toggling off one of two rows leaves a different row selected.
        movem.l d4/a2,-(sp)
        bsr     selection_selected_row
        bsr     selection_store_name
        movem.l (sp)+,d4/a2
.done:
        rts
.range:
        move.l  SELECT_ANCHOR(a6),d0
        beq.s   .single
        move.l  d0,-(sp)
        bsr     selection_clear
        move.l  (sp)+,d0
        move.l  d0,SELECT_ANCHOR(a6)
        move.l  d4,d1
        cmp.l   d1,d0
        bls.s   .ordered
        exg     d0,d1
.ordered:
        subq.l  #1,d0
        moveq   #1,d2
        bra.s   selection_fill

;------------------------------------------------------------------------------
; selection_set_single
; Input: A2 row, D4.L index plus one, A6 state with no remaining picks.
; Output: one selected row, anchor, count and cached name. Caller owns
; repaint scheduling. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
selection_set_single:
        move.l  d4,SELECT_ANCHOR(a6)
        moveq   #1,d0
        move.l  d0,ROW_PICK(a2)
        move.l  d0,SELECT_COUNT(a6)
        bra     selection_store_name

;------------------------------------------------------------------------------
; selection_paint_single
; Input: A2 clicked row, D4.L index plus one, D5.W screen row, A6 state.
; Output: one selected row and updated footer. Modifies D0-D3, A0-A1,
; selection, paint state and CCR. Only previously highlighted visible rows
; need erasing. selection_clear also clears picks outside the viewport.
; Keep a full repaint pending if the previous paint was incomplete.
;------------------------------------------------------------------------------
selection_paint_single:
        moveq   #0,d3
        tst.b   DRAW_PENDING(a6)
        bne     selection_click
        movem.l d4-d7/a2,-(sp)
        clr.l   DRAW_ERROR(a6)
        tst.l   SELECT_COUNT(a6)
        beq.s   .first
        ; A second attempt on the sole selection only needs to rearm
        ; the double-click timer and restore the anchor after a sort.
        cmpi.l  #1,SELECT_COUNT(a6)
        bne.s   .clear
        tst.l   ROW_PICK(a2)
        ble.s   .clear
        move.l  d4,SELECT_ANCHOR(a6)
        bra.s   .done
.clear:
        bsr     window_clear_highlights
        movem.l (sp),d4-d7/a2
        bsr     selection_clear
.first:
        ; No scan of the entire directory when nothing was selected.
        ; Keep the full repaint as a fallback until every write succeeds.
        st      DRAW_PENDING(a6)
        bsr     selection_set_single
        exg     d4,d5
        subq.l  #1,d5
        bsr     window_draw_entry
        bsr     window_paint_status
        tst.l   DRAW_ERROR(a6)
        bne.s   .done
        clr.b   DRAW_PENDING(a6)
.done:
        movem.l (sp)+,d4-d7/a2
        rts

;------------------------------------------------------------------------------
; selection_clear / selection_all
; Input: A6 state. Output: clear or select the complete current listing.
; Modifies D0-D3, A0-A1 and CCR. Reset the range anchor and schedule repaint.
;------------------------------------------------------------------------------
selection_clear:
        moveq   #0,d2
        bra.s   selection_whole
selection_all:
        moveq   #1,d2
selection_whole:
        clr.l   SELECT_ANCHOR(a6)
        bsr     directory_count
        move.l  d0,d1
        moveq   #0,d0

;------------------------------------------------------------------------------
; selection_fill
; Input: D0.L first index, D1.L exclusive end, D2.L 0 or 1, A6 state.
; Output: sets the range and count after a clear. Preserves A2.
; Modifies D0-D3, A0-A1 and CCR. Coordinates include both sorted groups.
;------------------------------------------------------------------------------
selection_fill:
        movem.l d4-d6/a2,-(sp)
        move.l  d0,d4
        move.l  d1,d5
        move.l  d2,d6
        sub.l   d0,d1
        tst.l   d6
        bne.s   .count
        moveq   #0,d1
.count:
        move.l  d1,SELECT_COUNT(a6)
        st      DRAW_PENDING(a6)
.next:
        cmp.l   d5,d4
        bhs.s   .done
        move.l  d4,d0
        bsr     directory_row_at
        move.l  d6,ROW_PICK(a2)
        addq.l  #1,d4
        bra.s   .next
.done:
        cmpi.l  #1,SELECT_COUNT(a6)
        bne.s   .restore
        bsr.s   selection_store_name
.restore:
        movem.l (sp)+,d4-d6/a2
        rts

;------------------------------------------------------------------------------
; selection_selected_row
; Input: A6 state with exactly one selected row. Output: A2 selected row.
; Modifies D0-D1, D4.L, A2 and CCR.
;------------------------------------------------------------------------------
selection_selected_row:
        moveq   #0,d4
.find:
        move.l  d4,d0
        bsr     directory_row_at
        addq.l  #1,d4
        tst.l   ROW_PICK(a2)
        ble.s   .find
        rts

;------------------------------------------------------------------------------
; selection_store_name
; Input: A2 sole selected row, A6 state. Output: counted footer name.
; Modifies D0-D3, A0-A1 and CCR. Cache the name on selection changes so
; redraws and sorting need no search through the listing.
;------------------------------------------------------------------------------
selection_store_name:
        lea     SELECT_NAME+2(a6),a1
        lea     ROW_NAME(a2),a0
        moveq   #0,d0
        move.b  ROW_NAME_LEN(a2),d0
        moveq   #NAME_MAX,d1
        bsr     format_name
        move.w  d0,SELECT_NAME(a6)
        rts

;------------------------------------------------------------------------------
; window_keyrow
; Input: D1.B keyboard matrix row. Output: D1.B pressed key bits, zero on
; HDOP error. Modifies D0-D3, A0-A1 and CCR. Use the KEYROW command format
; from SMSQ/E S*BASIC, with one row-number byte and an eight-bit reply.
;------------------------------------------------------------------------------
window_keyrow:
        movem.l d4-d7/a2-a3,-(sp)
        subq.l  #8,sp
        movea.l sp,a3
        move.w  #$0901,(a3)
        clr.l   2(a3)
        move.b  d1,6(a3)
        move.b  #2,7(a3)
        moveq   #SMS_HDOP,d0
        trap    #1
        addq.l  #8,sp
        tst.l   d0
        beq.s   .done
        moveq   #0,d1
.done:
        movem.l (sp)+,d4-d7/a2-a3
        rts
