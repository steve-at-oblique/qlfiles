;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_dialog.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Shared title, frame, buttons and field outlines for browser dialogs.
;==============================================================================

FORM_CLOSE_COL  equ     FORM_COLS-BUTTON_LEFT-CLOSE_WIDTH
FORM_RIGHT_COL  equ     FORM_COLS-BUTTON_LEFT-8 ; [Cancel]
FORM_FOOT_ROWS  equ     2                       ; button row and bottom margin

;------------------------------------------------------------------------------
; dialog_button
; Input: D4.W column and D5.W row relative to the dialog, A6 popup state.
; Output: D0.L and CCR positive for the primary button, negative for [X]
; or Cancel, zero for other cells. Modifies D0 and CCR.
;------------------------------------------------------------------------------
dialog_button:
        tst.w   d5
        bne.s   .footer
        cmpi.w  #FORM_CLOSE_COL,d4
        blo.s   .other
        cmpi.w  #FORM_CLOSE_COL+CLOSE_WIDTH,d4
        blo.s   .cancel
        bra.s   .other
.footer:
        bsr     popup_dialog_rows
        subq.w  #FORM_FOOT_ROWS,d0
        cmp.w   d0,d5
        bne.s   .other
        cmpi.w  #BUTTON_LEFT,d4
        blo.s   .other
        cmpi.w  #BUTTON_LEFT+BUTTON_WIDTH,d4
        blo.s   .accept
        cmpi.b  #POP_PROPERTIES,POPUP_KIND(a6)
        beq.s   .other                         ; read-only, no Cancel
        cmpi.w  #FORM_RIGHT_COL,d4
        blo.s   .other
        cmpi.w  #FORM_RIGHT_COL+8,d4
        bhs.s   .other
.cancel:
        moveq   #-1,d0
        rts
.accept:
        moveq   #1,d0
        rts
.other:
        moveq   #0,d0
        rts

;------------------------------------------------------------------------------
; dialog_frame
; Input: green popup background, A1 title, A2 padded primary button, D4.W
; top row, D5.W height, D6.W column, A6 state. Output: framed black body,
; title and buttons, white on black text selected. Modifies D0-D3, A0-A1,
; TEXT_BUFFER and CCR. Only the first paint needs the full frame.
;------------------------------------------------------------------------------
dialog_frame:
        movem.l d4-d5,-(sp)
        bsr     popup_line
        lea     close_text(pc),a1
        moveq   #FORM_CLOSE_COL,d1
        bsr     dialog_label
        moveq   #FRAME_WIDTH,d0
        moveq   #INK_BLACK,d1
        move.w  #FORM_COLS*CHAR_W-2*FRAME_WIDTH,d2
        move.w  d5,d3
        subq.w  #1,d3
        mulu    #CHAR_H,d3
        subq.w  #FRAME_WIDTH,d3
        moveq   #CHAR_H,d5
        bsr     dialog_block
        movem.l (sp),d4-d5
        add.w   d5,d4
        subq.w  #FORM_FOOT_ROWS,d4
        moveq   #BUTTON_LEFT*CHAR_W,d0
        moveq   #INK_GREEN,d1
        moveq   #BUTTON_WIDTH*CHAR_W,d2
        moveq   #CHAR_H+6,d3
        moveq   #-3,d5
        bsr     dialog_block
        movea.l a2,a1
        bsr     popup_line
        bsr     dialog_white
        cmpi.b  #POP_PROPERTIES,POPUP_KIND(a6)
        beq.s   .done
        lea     cancel_button(pc),a1
        moveq   #FORM_RIGHT_COL,d1
        bsr     dialog_label
.done:
        movem.l (sp)+,d4-d5
        rts

;------------------------------------------------------------------------------
; dialog_outline
; Input: D4.W first field row, D5.W number of text rows, D6.W dialog
; column, A6 state. Output: green frame with a black inset that keeps the
; caret separate from the border in Mode 4. Modifies D0-D3, A0-A1,
; TEXT_BUFFER and CCR. A program and its arguments may share a frame.
;------------------------------------------------------------------------------
dialog_outline:
        move.l  d5,-(sp)
        bsr     popup_edit_width
        mulu    #CHAR_W,d0
        move.w  d0,d2
        addq.w  #8,d2
        move.w  d5,d3
        mulu    #CHAR_H,d3
        addq.w  #6,d3
        moveq   #(BUTTON_LEFT+APPS_INSET)*CHAR_W-4,d0
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        bhs.s   .frame
        moveq   #(BUTTON_LEFT+SINGLE_INSET)*CHAR_W-4,d0
.frame:
        moveq   #INK_GREEN,d1
        moveq   #-3,d5
        movem.l d0/d2-d3,-(sp)
        bsr.s   dialog_block
        movem.l (sp)+,d0/d2-d3
        addq.w  #2,d0
        subq.w  #4,d2
        subq.w  #2,d3
        moveq   #INK_BLACK,d1
        moveq   #-2,d5
        bsr.s   dialog_block
        move.l  (sp)+,d5
        rts

;------------------------------------------------------------------------------
; dialog_rule / dialog_block
; Input: D4.W absolute row, D6.W dialog column, A6 state. Block takes D0.W
; relative X in pixels, D1 colour, D2.W width and D3.W height in pixels,
; D5.W signed pixel offset from the row. Output: horizontal divider or
; filled rectangle. Modifies D0-D3, A0-A1, TEXT_BUFFER and CCR.
;------------------------------------------------------------------------------
dialog_rule:
        move.l  d5,-(sp)
        moveq   #BUTTON_LEFT*CHAR_W,d0
        moveq   #INK_GREEN,d1
        move.w  #(FORM_COLS-2*BUTTON_LEFT)*CHAR_W,d2
        moveq   #1,d3
        moveq   #4,d5
        bsr.s   dialog_block
        move.l  (sp)+,d5
        rts

dialog_block:
        lea     TEXT_BUFFER(a6),a1
        move.w  d2,RECT_W(a1)
        move.w  d3,RECT_H(a1)
        move.w  d6,d2
        mulu    #CHAR_W,d2
        add.w   d0,d2
        move.w  d2,RECT_X(a1)
        move.w  d4,d2
        mulu    #CHAR_H,d2
        add.w   d5,d2
        move.w  d2,RECT_Y(a1)
        moveq   #IOW_BLOK,d0
        bra     window_io

;------------------------------------------------------------------------------
; dialog_label / dialog_white
; Input: A6 console state. Label takes A1 counted string, D1.W relative
; column, D4.W row and D6.W origin column. Output: draw label or select
; white text on black. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
dialog_label:
        add.w   d6,d1
        move.w  d4,d2
        bra     window_text
dialog_white:
        moveq   #IOW_SSTR,d0
        moveq   #INK_BLACK,d1
        bsr     window_io
        moveq   #INK_WHITE,d1
        bra     window_ink

;------------------------------------------------------------------------------
; dialog_buffer
; Input: D1.W relative column, D4.W row, D6.W dialog origin, A1 after the
; last formatted byte in TEXT_BUFFER and A6 state. Output: draw the text
; at that column. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
dialog_buffer:
        move.l  d6,-(sp)
        add.w   d1,d6
        subq.w  #BUTTON_LEFT,d6
        bsr     popup_buffer
        move.l  (sp)+,d6
        rts

;------------------------------------------------------------------------------
; dialog_file
; Input: D4.W title row, D6.W origin, A6 selected path. Output: display
; the complete filename and a divider for Open With or Run with Parameters.
; Leaves D4.W at the first field. Modifies D0-D4, A0-A1 and CCR.
;------------------------------------------------------------------------------
dialog_file:
        addq.w  #2,d4
        lea     .file(pc),a1
        bsr     popup_line
        addq.w  #SINGLE_INSET,d6
        bsr     file_path_line
        subq.w  #SINGLE_INSET,d6
        addq.w  #1,d4
        bsr     dialog_rule
        addq.w  #1,d4
        rts
.file:  dc.w    5
        dc.b    'File:',0

;------------------------------------------------------------------------------
; dialog_edit_row
; Input: A6 Path or parameter dialog. Output: D0.W relative row for pointer
; placement and field-only repaints. Modifies D0 and CCR.
;------------------------------------------------------------------------------
dialog_edit_row:
        moveq   #EDIT_ROW,d0
        cmpi.b  #POP_RUN_PARAMS,POPUP_KIND(a6)
        bne.s   .done
        moveq   #PARAM_ROW,d0
.done:
        rts

;------------------------------------------------------------------------------
; dialog_path / dialog_parameters / dialog_input
; Input: D4.W top row, D5.W height, D6.W column and A6 popup state.
; Input also takes A1 label, A2 hint and D4.W field row at dialog_input.
; Output: framed form with a focused single-line editor. The full path fits
; and longer parameter strings scroll. Modifies D0-D5, A0-A2 and CCR.
;------------------------------------------------------------------------------
dialog_path:
        lea     location_label(pc),a1
        lea     dialog_open(pc),a2
        bsr     dialog_frame
        addq.w  #EDIT_ROW,d4
        lea     dialog_path_label(pc),a1
        lea     .example(pc),a2
        bra.s   dialog_input
.example:
        dc.w    .end-.example-2
        dc.b    'Example: win1_sources_'
.end:
        even

dialog_parameters:
        lea     .title(pc),a1
        lea     .run(pc),a2
        bsr     dialog_frame
        bsr     dialog_file
        lea     apps_args(pc),a1
        lea     .hint(pc),a2
        bra.s   dialog_input
.title: dc.w    19
        dc.b    'Run with Parameters',0
.run:   dc.w    BUTTON_WIDTH
        dc.b    '  [Run]   '
.hint:  dc.w    .end-.hint-2
        dc.b    'Leave blank to run without parameters.'
.end:
        even

dialog_input:
        move.l  a1,-(sp)
        moveq   #1,d5
        bsr     dialog_outline
        moveq   #INK_GREEN,d1
        bsr     window_ink
        movea.l (sp)+,a1
        bsr     popup_line
        addq.w  #SINGLE_INSET,d6
        bsr     popup_draw_edit
        bsr     dialog_white
        addq.w  #2,d4
        movea.l a2,a1
        bsr     popup_line
        subq.w  #SINGLE_INSET,d6
        addq.w  #1,d4
        bra     dialog_rule

dialog_path_label:
                dc.w    4
                dc.b    'Path'
dialog_open:    dc.w    BUTTON_WIDTH
                dc.b    '  [Open]  '
dialog_ok:      dc.w    BUTTON_WIDTH
                dc.b    '   [OK]   '
