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
; dialog_edit_hit
; Input: D6.B Hit, A6 state. Output: Z set to type a space immediately,
; clear to test controls at D4.W column, D5.W row. D6.B is Space if held,
; Hit otherwise. Modifies D0-D6, A0-A1 and CCR.
; CTL1 Fire shares the Space key. In -j mode give controls first refusal,
; retaining the space for text entry when the pointer is over the editor.
;------------------------------------------------------------------------------
dialog_edit_hit:
        bsr     popup_cell
        moveq   #1,d1
        bsr     window_keyrow
        btst    #6,d1
        beq.s   .pointer
        moveq   #' ',d6
        tst.b   JOYSTICK(a6)
        rts
.pointer:
        tst.b   d6
        rts

;------------------------------------------------------------------------------
; dialog_button
; Input: D4.W column and D5.W row relative to the dialog, A6 popup state.
; Output: D0.L and CCR positive for the primary button, negative for [X]
; or the secondary button, zero for other cells. Modifies D0 and CCR.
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
        move.l  a1,-(sp)
        bsr.s   dialog_secondary
        movea.l (sp)+,a1
        beq.s   .other
        cmp.w   d0,d4
        blo.s   .other
        cmpi.w  #FORM_COLS-BUTTON_LEFT,d4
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
; dialog_secondary
; Input: A6 popup state. Output: A1 counted secondary button, D0.W column,
; or D0.W zero and Z set when absent. Modifies D0, A1 and CCR. Keep the
; report footer and hit area in step when Next changes to Done.
;------------------------------------------------------------------------------
dialog_secondary:
        lea     cancel_button(pc),a1
        cmpi.b  #POP_DELETE_ERRORS,POPUP_KIND(a6)
        blo.s   .place
        beq.s   .deletions
        cmpi.b  #POP_TRANSFER_REPORT,POPUP_KIND(a6)
        beq.s   .transfer
        cmpi.b  #POP_TRANSFER_COLLISION,POPUP_KIND(a6)
        beq.s   .place
        cmpi.b  #POP_RUN_PARAMS,POPUP_KIND(a6)
        beq.s   .place
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        bhs.s   .place
        bra.s   .none                         ; read-only properties and errors
.deletions:
        move.l  FAIL_NUMBER(a6),d0
        cmp.l   FAIL_COUNT(a6),d0
        bhs.s   .none
        bra.s   .done
.transfer:
        tst.l   TRANSFER_NEXT(a6)
        bmi.s   .none
.done:
        lea     done_button(pc),a1
.place:
        moveq   #FORM_COLS-BUTTON_LEFT,d0
        sub.w   (a1),d0
        rts
.none:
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
        bsr     dialog_secondary
        beq.s   .done
        move.w  d0,d1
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
; dialog_file / dialog_context
; Input: D4.W title row, D6.W origin, A6 state. Use the selected file or
; supply A0 counted path and A1 caption at dialog_context. Output: path and
; divider, D4.W at first field. Modifies D0-D4, A0-A1, TEXT_BUFFER and CCR.
;------------------------------------------------------------------------------
dialog_file:
        lea     ACTION_PATH(a6),a0
        lea     .file(pc),a1
        bra.s   dialog_context
.file:  dc.w    5
        dc.b    'File:',0
dialog_context:
        addq.w  #2,d4
        bsr.s   dialog_path_row
        addq.w  #1,d4
        bsr     dialog_rule
        addq.w  #1,d4
        rts

;------------------------------------------------------------------------------
; dialog_path_row
; Input: A0 counted path, A1 caption, D4.W row, D6.W origin, A6 state.
; Output: caption and path with control bytes made visible.
; Modifies D0-D3, A0-A1, TEXT_BUFFER and CCR.
;------------------------------------------------------------------------------
dialog_path_row:
        move.l  a0,-(sp)
        bsr     popup_line
        movea.l (sp)+,a0
        addq.w  #SINGLE_INSET,d6
        bsr     file_path_text
        subq.w  #SINGLE_INSET,d6
        rts

;------------------------------------------------------------------------------
; dialog_edit_row
; Input: A6 single-field dialog. Output: D0.W relative row for pointer
; placement and field-only repaints. Modifies D0 and CCR.
;------------------------------------------------------------------------------
dialog_edit_row:
        moveq   #EDIT_ROW,d0
        cmpi.b  #POP_LOCATION,POPUP_KIND(a6)
        beq.s   .done
        moveq   #CONTEXT_ROW,d0
.done:
        rts

;------------------------------------------------------------------------------
; dialog_name
; Input: D4.W top row, D5.W height, D6.W column, D7.W popup kind, A6 state.
; Output: focused name editor below the original item, parent directory or
; saved Favorite target. Modifies D0-D5, A0-A2, TEXT_BUFFER and CCR.
;------------------------------------------------------------------------------
dialog_name:
        lea     rename_label(pc),a1
        cmpi.w  #POP_RENAME,d7
        beq.s   .frame
        lea     folder_label(pc),a1
        cmpi.w  #POP_NEW_FOLDER,d7
        beq.s   .frame
        lea     favorite_rename_label(pc),a1
        cmpi.w  #POP_FAVORITE_NAME,d7
        beq.s   .frame
        lea     add_favorite_label(pc),a1
.frame:
        lea     dialog_ok(pc),a2
        bsr     dialog_frame
        lea     .name_hint(pc),a2
        lea     ACTION_PATH(a6),a0
        cmpi.w  #POP_RENAME,d7
        beq.s   .show
        lea     CURRENT_PATH(a6),a0
        cmpi.w  #POP_NEW_FOLDER,d7
        beq.s   .show
        lea     CONFIG_TARGET(a6),a0
        lea     .favorite_hint(pc),a2
.show:
        bsr     dialog_path_context
        lea     dialog_name_label(pc),a1
        bra     dialog_input
.name_hint:
        dc.w    .end_name-.name_hint-2
        dc.b    'Enter the name without the path.'
.end_name:
        even
.favorite_hint:
        dc.w    .end_favorite-.favorite_hint-2
        dc.b    'This name appears in the sidebar.'
.end_favorite:
        even

;------------------------------------------------------------------------------
; dialog_path_context
; Input and output as dialog_context with A0 counted path. Supplies the
; Path caption. Modifies D0-D4, A0-A1, TEXT_BUFFER and CCR.
;------------------------------------------------------------------------------
dialog_path_context:
        lea     .path(pc),a1
        bra     dialog_context
.path:  dc.w    5
        dc.b    'Path:',0

;------------------------------------------------------------------------------
; dialog_delete
; Input: D4.W top row, D5.W height, D6.W column, A6 prepared selection.
; Output: confirmation for one full path or a batch in the current directory.
; Modifies D0-D4, A0-A2, TEXT_BUFFER and CCR. The warning reflects the
; inspection at confirmation time and never changes the marked folders.
;------------------------------------------------------------------------------
dialog_delete:
        lea     delete_label(pc),a1
        lea     .delete(pc),a2
        bsr     dialog_frame
        lea     CURRENT_PATH(a6),a0
        cmpi.l  #1,SELECT_COUNT(a6)
        bne.s   .context
        lea     ACTION_PATH(a6),a0
.context:
        bsr     dialog_path_context
        lea     .question(pc),a0
        bsr     file_property_prefix
        move.l  SELECT_COUNT(a6),d0
        bsr     format_uint
        lea     .items(pc),a0
        cmpi.l  #1,SELECT_COUNT(a6)
        bne.s   .count
        lea     .item(pc),a0
.count:
        move.w  (a0)+,d0
        bsr     bytes_copy
        bsr     popup_buffer
        addq.w  #2,d4
        lea     .permanent(pc),a1
        tst.b   DELETE_TREE(a6)
        beq.s   .warning
        lea     .tree(pc),a1
.warning:
        bsr     popup_line
        addq.w  #1,d4
        bra     dialog_rule
.delete:
        dc.w    BUTTON_WIDTH
        dc.b    ' [Delete] '
.question:
        dc.w    .end_question-.question-2
        dc.b    'Permanently delete '
.end_question:
        even
.item:  dc.w    6
        dc.b    ' item?'
.items: dc.w    7
        dc.b    ' items?',0
.permanent:
        dc.w    .end_permanent-.permanent-2
        dc.b    'This cannot be undone.'
.end_permanent:
        even
.tree:  dc.w    .end_tree-.tree-2
        dc.b    'Includes all files and subfolders.'
.end_tree:
        even

;------------------------------------------------------------------------------
; dialog_action_error
; Input: D4.W top row, D5.W height, D6.W column, D7.W popup kind, A6 state.
; Output: attempted name or file and the error in a read-only dialog.
; Name validation can fail before a complete target path has been built.
; Modifies D0-D4, A0-A2, TEXT_BUFFER and CCR.
;------------------------------------------------------------------------------
dialog_action_error:
        lea     dialog_done(pc),a2
        cmpi.w  #POP_RUN_ERROR,d7
        bhs.s   .file
        lea     rename_error_label(pc),a1
        cmpi.w  #POP_RENAME_ERROR,d7
        beq.s   .name
        lea     folder_error_label(pc),a1
.name:
        bsr     dialog_frame
        lea     EDIT_NAME(a6),a0
        lea     .caption(pc),a1
        bsr     dialog_context
        bra.s   .reason
.file:
        lea     run_error_label(pc),a1
        cmpi.w  #POP_RUN_ERROR,d7
        beq.s   .path
        lea     properties_error_label(pc),a1
.path:
        bsr     dialog_frame
        bsr     dialog_file
.reason:
        move.l  ACTION_ERROR(a6),d0
        bra.s   dialog_error_line
.caption:
        dc.w    5
        dc.b    'Name:',0

;------------------------------------------------------------------------------
; dialog_error_line
; Input: D0.L error, D4.W row, D5.W height, D6.W origin, A6 state. Output:
; reason or numeric code and footer rule. Modifies D0-D4, A0-A1, TEXT_BUFFER
; and CCR. A batch error sits one row higher than an individual failure.
;------------------------------------------------------------------------------
dialog_error_line:
        bsr     format_error_reason
        move.l  a0,d1
        beq.s   .number
        movea.l a0,a1
        bsr     popup_line
        bra.s   .rule
.number:
        lea     TEXT_BUFFER(a6),a1
        lea     error_text(pc),a0
        bsr     format_error_number
        bsr     popup_buffer
.rule:
        move.w  POPUP_ROW(a6),d4
        add.w   d5,d4
        subq.w  #FORM_FOOT_ROWS+1,d4
        bra     dialog_rule

;------------------------------------------------------------------------------
; dialog_report_frame
; Input: A1 title, D4.W top row, D5.W height, D6.W column, A6 report.
; Output: Next and Done when more failures remain, otherwise Done alone.
; Modifies D0-D3, A0-A2, TEXT_BUFFER and CCR.
;------------------------------------------------------------------------------
dialog_report_frame:
        move.l  a1,-(sp)
        bsr     dialog_secondary
        movea.l (sp)+,a1
        lea     dialog_done(pc),a2
        beq     dialog_frame
        lea     .next(pc),a2
        bra     dialog_frame
.next:  dc.w    BUTTON_WIDTH
        dc.b    '  [Next]  '

;------------------------------------------------------------------------------
; dialog_delete_report
; Input: D4.W top row, D5.W height, D6.W column, A6 retained failure list.
; Output: selected item's full path, failure number and first error. Borrows
; the row until action_report_close. Modifies D0-D4, A0-A2, ACTION_PATH,
; TEXT_BUFFER and CCR.
;------------------------------------------------------------------------------
dialog_delete_report:
        lea     .title(pc),a1
        bsr     dialog_report_frame
        bsr     action_failure_row
        bsr     action_row_path
        lea     ACTION_PATH(a6),a0
        bsr     dialog_path_context
        lea     .failed(pc),a0
        bsr     file_property_prefix
        move.l  FAIL_NUMBER(a6),d0
        bsr     format_uint
        move.b  #'/',(a1)+
        move.l  FAIL_COUNT(a6),d0
        bsr     format_uint
        bsr     popup_buffer
        addq.w  #2,d4
        move.l  ROW_PICK(a2),d0
        bra     dialog_error_line
.title: dc.w    13
        dc.b    'Delete report',0
.failed:
        dc.w    12
        dc.b    'Failed item '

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
        bra     dialog_input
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
        bra     dialog_input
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
        subq.w  #SINGLE_INSET,d6
        cmpi.b  #POP_RUN_PARAMS,POPUP_KIND(a6)
        bne.s   .hint
        lea     .remember(pc),a1
        move.b  PARAM_REMEMBER(a6),d0
        bsr.s   .option
        addq.w  #1,d4
        lea     .double(pc),a1
        moveq   #-1,d0
        tst.b   PARAM_REMEMBER(a6)
        beq.s   .disabled
        move.b  PARAM_DOUBLE(a6),d0
.disabled:
        bsr.s   .option
        addq.w  #1,d4
.hint:
        movea.l a2,a1
        bsr     popup_line
        addq.w  #1,d4
        bra     dialog_rule

; D0.B negative for disabled, zero for clear, positive for checked.
; A1 counted label, D4/D6 origin. Writes one row, changes D0-D3/A0-A1/CCR.
.option:
        move.l  a1,-(sp)
        tst.b   d0
        bmi.s   .unavailable
        beq.s   .empty
        lea     .checked(pc),a1
        bra.s   .draw
.unavailable:
        lea     .off(pc),a1
        bra.s   .draw
.empty:
        lea     .clear(pc),a1
.draw:
        bsr     popup_line
        movea.l (sp)+,a1
        moveq   #BUTTON_LEFT+4,d1
        bra     dialog_label
.checked: dc.w  3
        dc.b    '[x]',0
.clear: dc.w    3
        dc.b    '[ ]',0
.off:   dc.w    3
        dc.b    '[-]',0
.remember:
        dc.w    REMEMBER_COLS-4
        dc.b    'Remember parameters'
.remember_end:
        even
.double:
        dc.w    DOUBLE_COLS-4
        dc.b    'Use these parameters on double-click'
.double_end:
REMEMBER_COLS   equ     .remember_end-.remember-2+4
DOUBLE_COLS     equ     .double_end-.double-2+4
        even

dialog_name_label:
                dc.w    4
                dc.b    'Name'
dialog_path_label:
                dc.w    4
                dc.b    'Path'
dialog_open:    dc.w    BUTTON_WIDTH
                dc.b    '  [Open]  '
dialog_ok:      dc.w    BUTTON_WIDTH
                dc.b    '   [OK]   '
dialog_done:    dc.w    BUTTON_WIDTH
                dc.b    '  [Done]  '
