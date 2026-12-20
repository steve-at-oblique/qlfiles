;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_transfer_ui.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Clipboard menu commands, progress, collision questions and paste reports.
;==============================================================================

CHOICE_REPLACE  equ     1
CHOICE_REPLACE_ALL equ   2
CHOICE_SKIP     equ     3
CHOICE_SKIP_ALL equ     4
CHOICE_CANCEL   equ     5
CHOICE_BUTTON_ROW equ   DETAIL_ROWS-FORM_FOOT_ROWS
CHOICE_ALL_ROW  equ     CHOICE_BUTTON_ROW-2
REPLACE_ALL_COL equ     24
SKIP_ALL_COL    equ     FORM_COLS-BUTTON_LEFT-10
SKIP_COL        equ     (FORM_COLS-6)/2

;------------------------------------------------------------------------------
; transfer_menu_prepare / transfer_menu_paste
; Input: A6 state with menu kind set (Prepare), D7.W original kind (Paste).
; Output: optional Paste row or transfer to a physical directory. Modifies
; D0-D3, A0-A1 and CCR. Sidebar destinations leave navigation untouched.
;------------------------------------------------------------------------------
transfer_menu_prepare:
        clr.b   CLIP_PASTE_ROW(a6)
        cmpi.b  #POP_MENU_DEVICE,POPUP_KIND(a6)
        beq.s   .check
        cmpi.b  #POP_MENU_FAVORITE,POPUP_KIND(a6)
        beq.s   .check
        cmpi.b  #POP_MENU_EMPTY,POPUP_KIND(a6)
        bne.s   .done
        tst.w   CURRENT_PATH(a6)
        beq.s   .done
.check:
        bsr     clipboard_available
        tst.l   d0
        bne.s   .done
        bsr     popup_menu_rows
        addq.b  #1,d0
        move.b  d0,CLIP_PASTE_ROW(a6)
.done:
        rts

transfer_menu_paste:
        cmpi.w  #POP_MENU_DEVICE,d7
        beq.s   .device
        cmpi.w  #POP_MENU_FAVORITE,d7
        beq.s   .favorite
        lea     CURRENT_PATH(a6),a0
        bra     transfer_paste
.device:
        move.w  SIDEBAR_TARGET(a6),d0
        bsr     device_at
        bsr     device_path
        bra     transfer_paste
.favorite:
        move.w  SIDEBAR_TARGET(a6),d0
        bsr     favorite_at
        lea     FAVORITE_PATH(a0),a0
        bra     transfer_paste

;------------------------------------------------------------------------------
; transfer_status_text
; Input: A6 state, A1 output buffer. Output: A1 advanced past progress text.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
transfer_status_text:
        lea     transfer_copying(pc),a0
        cmpi.b  #CLIP_CUT,CLIP_MODE(a6)
        bne.s   .label
        lea     transfer_moving(pc),a0
.label:
        move.w  (a0)+,d0
        bsr     bytes_copy
        move.l  TRANSFER_INDEX(a6),d0
        bsr     format_uint
        move.b  #'/',(a1)+
        move.l  CLIP_TOTAL(a6),d0
        bsr     format_uint
        move.l  TRANSFER_BYTES(a6),d0
        beq.s   .done
        move.b  #' ',(a1)+
        move.b  #' ',(a1)+
        bsr     format_uint
        lea     transfer_remaining(pc),a0
        move.w  (a0)+,d0
        bsr     bytes_copy
.done:
        rts

;------------------------------------------------------------------------------
; transfer_choose_collision
; Input: A4 transfer frame, A6 state. Output: D0.L zero to replace,
; TRANSFER_SKIPPED/TRANSFER_CANCEL, or a PE error. Modifies D0-D3, A0-A1
; and CCR. Keeps the caller's clipboard lock while awaiting the choice.
;------------------------------------------------------------------------------
transfer_choose_collision:
        cmpi.b  #CHOICE_REPLACE_ALL,TRANSFER_POLICY(a6)
        beq     .replace
        cmpi.b  #CHOICE_SKIP_ALL,TRANSFER_POLICY(a6)
        beq     .skip
        ; Transfer scans omit header probes. Resolve short driver records
        ; only for this pair, once, before the modal wait and any redraws.
        cmpi.l  #SIZE_UNKNOWN,TF_FROM_INFO+ROW_BYTES(a4)
        bne.s   .destination
        lea     TF_SOURCE(a4),a0
        bsr     directory_payload_size
        move.l  d0,TF_FROM_INFO+ROW_BYTES(a4)
.destination:
        cmpi.l  #SIZE_UNKNOWN,TF_TO_INFO+ROW_BYTES(a4)
        bne.s   .prompt
        lea     TF_DEST(a4),a0
        bsr     directory_payload_size
        move.l  d0,TF_TO_INFO+ROW_BYTES(a4)
.prompt:
        move.l  a4,TRANSFER_FRAME(a6)          ; both paths live through the modal wait
        clr.b   TRANSFER_CHOICE(a6)
        moveq   #POP_TRANSFER_COLLISION,d0
        bsr     popup_dialog
.wait:
        tst.b   DRAW_PENDING(a6)
        beq.s   .event
        bsr     window_redraw
        tst.l   d0
        beq.s   .event
        cmpi.l  #ERR_NC,d0
        bne.s   .close
.event:
        bsr     window_event
        tst.l   d0
        bne.s   .close
        move.b  TRANSFER_CHOICE(a6),d0
        beq.s   .wait
        cmpi.b  #CHOICE_REPLACE_ALL,d0
        beq.s   .policy
        cmpi.b  #CHOICE_SKIP_ALL,d0
        bne.s   .decide
.policy:
        move.b  d0,TRANSFER_POLICY(a6)
.decide:
        cmpi.b  #CHOICE_REPLACE_ALL,d0
        bls.s   .replace_close
        cmpi.b  #CHOICE_CANCEL,d0
        beq.s   .cancel
        moveq   #TRANSFER_SKIPPED,d0
        bra.s   .close
.cancel:
        moveq   #TRANSFER_CANCEL,d0
        bra.s   .close
.replace_close:
        moveq   #0,d0
.close:
        clr.l   TRANSFER_FRAME(a6)
        move.l  d0,-(sp)
        bsr     popup_close
        tst.b   DRAW_PENDING(a6)
        beq.s   .closed
        bsr     window_draw                    ; fallback before resuming transfer
.closed:
        move.l  (sp)+,d0
        rts
.replace:
        moveq   #0,d0
        rts
.skip:
        moveq   #TRANSFER_SKIPPED,d0
        rts

;------------------------------------------------------------------------------
; transfer_batch_error / transfer_report
; Input: D0.L capture result (Batch Error) or A6 paste result state.
; Output: summary if needed, retaining clipboard paths only while the
; report is displayed. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
transfer_batch_error:
        tst.l   d0
        beq.s   transfer_report_done
        move.l  d0,TRANSFER_ERROR(a6)
        clr.l   TRANSFER_DONE(a6)
        clr.l   TRANSFER_FAILED(a6)
        clr.l   TRANSFER_OMIT(a6)
        clr.b   TRANSFER_STOP(a6)

transfer_report:
        st      DRAW_PENDING(a6)               ; remove progress even for a sidebar-only paste
        move.l  TRANSFER_ERROR(a6),d0
        or.l    TRANSFER_FAILED(a6),d0
        bne.s   .open
        ; A deliberate skip or cancel needs no confirmation for one file.
        ; A folder or batch may already have copied other files.
        cmpi.l  #1,CLIP_TOTAL(a6)
        bne.s   .summary
        cmpi.b  #TYPE_DIR,TRANSFER_TYPE_TOP(a6)
        bne.s   .done
.summary:
        tst.l   TRANSFER_OMIT(a6)
        bne.s   .open
        tst.b   TRANSFER_STOP(a6)
        bne.s   .open
.done:
        bra     transfer_report_free
.open:
        moveq   #-1,d0
        move.l  d0,TRANSFER_PAGE(a6)
        move.l  d0,TRANSFER_NEXT(a6)
        tst.l   TRANSFER_FAILED(a6)
        beq.s   .show
        move.l  a2,-(sp)
        tst.l   TRANSFER_ERROR(a6)
        bne.s   .look_ahead
        bsr.s   transfer_next_failure
        move.l  d0,TRANSFER_PAGE(a6)
.look_ahead:
        ; Cache the next failure once per page for painting and hit testing.
        ; A batch error precedes any individual failures.
        bsr.s   transfer_next_failure
        move.l  d0,TRANSFER_NEXT(a6)
        movea.l (sp)+,a2
.show:
        moveq   #POP_TRANSFER_REPORT,d0
        bra     popup_dialog
transfer_report_done:
        rts

;------------------------------------------------------------------------------
; transfer_report_free
; Input: A6 state. Output: releases clipboard records and any nested
; path details. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
transfer_report_free:
        move.l  a2,-(sp)
        bsr     clipboard_free
        lea     TRANSFER_LIMIT_REPORTS(a6),a2
        bsr     directory_free
        movea.l (sp)+,a2
        rts

;------------------------------------------------------------------------------
; transfer_next_failure
; Input: A6 active paste report. Output: D0.L next failed record index
; or -1, A2 matching row or zero. Modifies D0-D1, A2 and CCR.
;------------------------------------------------------------------------------
transfer_next_failure:
        move.l  d4,-(sp)
        move.l  TRANSFER_PAGE(a6),d4
.next:
        addq.l  #1,d4
        move.l  d4,d0
        bsr     clipboard_item
        move.l  a2,d0
        beq.s   .none
        tst.l   CLIP_RECORD_STATUS(a2)
        bpl.s   .next
        move.l  d4,d0
        bra.s   .done
.none:
        moveq   #-1,d0
.done:
        move.l  (sp)+,d4
        rts

;------------------------------------------------------------------------------
; transfer_dialog_event
; Input: D6.B PE key, D7.W collision or report kind, A6 state. Output:
; collision choice or report page/dismissal. Modifies D0-D5, A0-A2 and CCR.
;------------------------------------------------------------------------------
transfer_dialog_event:
        cmpi.w  #POP_TRANSFER_REPORT,d7
        beq.s   .report
        cmpi.b  #KEY_ESCAPE,d6
        beq.s   .cancel
        cmpi.b  #KEY_HIT,d6
        bne.s   .done
        bsr     popup_cell
        bsr     dialog_button
        bmi.s   .cancel
        bne.s   .replace
        cmpi.w  #CHOICE_ALL_ROW,d5
        beq.s   .all
        cmpi.w  #CHOICE_BUTTON_ROW,d5
        bne.s   .done
        subi.w  #SKIP_COL,d4
        cmp.w   skip_button(pc),d4
        bhs.s   .done
        moveq   #CHOICE_SKIP,d0
        bra.s   .choice
.all:
        subi.w  #REPLACE_ALL_COL,d4
        cmp.w   replace_all_button(pc),d4
        blo.s   .replace_all
        subi.w  #SKIP_ALL_COL-REPLACE_ALL_COL,d4
        cmp.w   skip_all_button(pc),d4
        bhs.s   .done
        moveq   #CHOICE_SKIP_ALL,d0
        bra.s   .choice
.cancel:
        moveq   #CHOICE_CANCEL,d0
        bra.s   .choice
.replace:
        moveq   #CHOICE_REPLACE,d0
        bra.s   .choice
.replace_all:
        moveq   #CHOICE_REPLACE_ALL,d0
.choice:
        move.b  d0,TRANSFER_CHOICE(a6)
.done:
        rts
.report:
        cmpi.b  #KEY_ESCAPE,d6
        beq.s   .dismiss
        cmpi.b  #KEY_HIT,d6
        bne.s   .done
        bsr     popup_cell
        bsr     dialog_button
        beq.s   .done
        bmi.s   .dismiss
        move.l  TRANSFER_NEXT(a6),d0
        bmi.s   .dismiss
        move.l  d0,TRANSFER_PAGE(a6)
        bsr     transfer_next_failure
        move.l  d0,TRANSFER_NEXT(a6)
        bset    #DRAW_DIALOG_BIT,DRAW_PENDING(a6)
        rts
.dismiss:
        bsr     transfer_report_free
        bra     popup_close

;------------------------------------------------------------------------------
; transfer_dialog_draw
; Input: D4.W top row, D5.W height, D6.W column, D7.W kind, A6 state.
; Output: collision prompt or clipboard report. The prompt borrows the
; suspended transfer frame. Modifies D0-D5, A0-A2, TEXT_BUFFER and CCR.
;------------------------------------------------------------------------------
transfer_dialog_draw:
        cmpi.w  #POP_TRANSFER_REPORT,d7
        beq     .report
        lea     transfer_exists(pc),a1
        lea     replace_button(pc),a2
        bsr     dialog_frame
        movea.l TRANSFER_FRAME(a6),a2
        addq.w  #2,d4
        lea     TF_SOURCE(a2),a0
        lea     .from(pc),a1
        bsr     dialog_path_row
        lea     TF_FROM_INFO(a2),a0
        bsr     transfer_file_details
        lea     TF_DEST(a2),a0
        lea     .to(pc),a1
        bsr     dialog_path_row
        lea     TF_TO_INFO(a2),a0
        bsr     transfer_file_details
        lea     .remaining(pc),a1
        bsr     popup_line
        lea     replace_all_button(pc),a1
        moveq   #REPLACE_ALL_COL,d1
        bsr     dialog_label
        lea     skip_all_button(pc),a1
        moveq   #SKIP_ALL_COL,d1
        bsr     dialog_label
        addq.w  #1,d4
        bsr     dialog_rule
        addq.w  #1,d4
        lea     skip_button(pc),a1
        moveq   #SKIP_COL,d1
        bra     dialog_label
.from:  dc.w    5
        dc.b    'From:',0
.to:    dc.w    3
        dc.b    'To:',0
.remaining:
        dc.w    19
        dc.b    'Remaining conflicts',0
.report:
        lea     .title(pc),a1
        bsr     dialog_report_frame
        addq.w  #2,d4
        lea     transfer_done_text(pc),a0
        bsr     file_property_prefix
        move.l  TRANSFER_DONE(a6),d0
        bsr     format_uint
        lea     transfer_failed_text(pc),a0
        move.w  (a0)+,d0
        bsr     bytes_copy
        move.l  TRANSFER_FAILED(a6),d0
        bsr     format_uint
        lea     transfer_skipped_text(pc),a0
        move.w  (a0)+,d0
        bsr     bytes_copy
        move.l  TRANSFER_OMIT(a6),d0
        bsr     format_uint
        bsr     popup_buffer
        addq.w  #1,d4
        bsr     dialog_rule
        addq.w  #1,d4
        move.l  TRANSFER_PAGE(a6),d0
        bmi.s   .batch_detail
        bsr     clipboard_item
        movea.l a2,a0
        move.l  CLIP_RECORD_STATUS(a2),d0
        move.l  d0,-(sp)
        cmpi.l  #TRANSFER_PATH_LIMIT,d0
        bne.s   .item_path
        bsr     transfer_limit_report_path
.item_path:
        lea     .from(pc),a1
        bsr     dialog_path_row
        addq.w  #2,d4
        move.l  (sp)+,d0
        bra     dialog_error_line
.batch_detail:
        move.l  TRANSFER_ERROR(a6),d0
        beq.s   .summary
        addq.w  #1,d4
        bra     dialog_error_line
.summary:
        lea     .skipped(pc),a1
        tst.b   TRANSFER_STOP(a6)
        beq.s   .message
        lea     transfer_canceled_text(pc),a1
.message:
        addq.w  #1,d4
        bsr     popup_line
        addq.w  #2,d4
        bra     dialog_rule
.title: dc.w    16
        dc.b    'Clipboard report'
.skipped:
        dc.w    .end-.skipped-2
        dc.b    'Existing files were skipped.'
.end:
        even

;------------------------------------------------------------------------------
; transfer_file_details
; Input: A0 saved ROW_BYTES/ROW_DATE pair, D4.W path row, D6.W origin,
; A6 state. Output: byte count and update timestamp beneath the path,
; separator and D4.W advanced to the next section. Modifies D0-D4, A0-A1,
; TEXT_BUFFER and CCR. A dash distinguishes missing data from a zero size.
;------------------------------------------------------------------------------
transfer_file_details:
        addq.w  #1,d4
        move.l  ROW_DATE(a0),-(sp)
        move.l  ROW_BYTES(a0),d0
        lea     TEXT_BUFFER(a6),a1
        cmpi.l  #SIZE_UNKNOWN,d0
        beq.s   .unknown
        bsr     format_size
        lea     file_bytes(pc),a0
        moveq   #6,d0
        bsr     bytes_copy
        bra.s   .size
.unknown:
        move.b  #'-',(a1)+
.size:
        moveq   #BUTTON_LEFT+SINGLE_INSET,d1
        bsr     dialog_buffer
        lea     TEXT_BUFFER(a6),a1
        move.l  (sp)+,d0
        beq.s   .missing
        bsr     format_timestamp
        bra.s   .date
.missing:
        move.b  #'-',(a1)+
.date:
        moveq   #FORM_COLS-BUTTON_LEFT-TIMESTAMP_WIDTH,d1
        bsr     dialog_buffer
        addq.w  #1,d4
        bsr     dialog_rule
        addq.w  #1,d4
        rts

;------------------------------------------------------------------------------
; transfer_limit_report_path
; Input: A0 top-level source, A6 current report page. Output: A0 nested
; source if retained, otherwise the original path. Modifies D0-D2, A2 and
; CCR. The report page is the original clipboard index, even after a CUT.
;------------------------------------------------------------------------------
transfer_limit_report_path:
        moveq   #0,d2
.next:
        move.l  d2,d0
        lea     TRANSFER_LIMIT_REPORTS(a6),a2
        bsr     directory_list_row
        move.l  a2,d0
        beq.s   .done
        move.l  CLIP_RECORD_STATUS(a2),d0
        cmp.l   TRANSFER_PAGE(a6),d0
        beq.s   .found
        addq.l  #1,d2
        bra.s   .next
.found:
        movea.l a2,a0
.done:
        rts

cut_label:
        dc.w    3
        dc.b    'Cut'
        even
copy_label:
        dc.w    4
        dc.b    'Copy'
paste_label:
        dc.w    5
        dc.b    'Paste'
        even
replace_button:
        dc.w    BUTTON_WIDTH
        dc.b    '[Replace] '
replace_all_button:
        dc.w    13
        dc.b    '[Replace All]'
        even
skip_button:
        dc.w    6
        dc.b    '[Skip]'
skip_all_button:
        dc.w    10
        dc.b    '[Skip All]'
transfer_exists:
        dc.w    23
        dc.b    'Destination file exists'
        even
transfer_copying:
        dc.w    8
        dc.b    'Copying '
transfer_moving:
        dc.w    7
        dc.b    'Moving '
        even
transfer_remaining:
        dc.w    11
        dc.b    ' bytes left'
        even
transfer_done_text:
        dc.w    5
        dc.b    'Done '
        even
transfer_failed_text:
        dc.w    10
        dc.b    '   Failed '
transfer_skipped_text:
        dc.w    11
        dc.b    '   Skipped '
        even
transfer_canceled_text:
        dc.w    14
        dc.b    'Paste canceled'
