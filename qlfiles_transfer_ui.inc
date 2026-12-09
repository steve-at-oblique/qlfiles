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

TRANSFER_DIALOG_COLS equ  47
CHOICE_REPLACE  equ     1
CHOICE_REPLACE_ALL equ   2
CHOICE_SKIP     equ     3
CHOICE_SKIP_ALL equ     4
CHOICE_CANCEL   equ     5
CHOICE_ROW      equ     3
CHOICE_LEFT     equ     2
CHOICE_MIDDLE   equ     15
CHOICE_RIGHT    equ     32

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
; transfer_progress / transfer_status_text
; Input: A6 state. Output: updated footer or A1 advanced past its text
; when building a full repaint. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
transfer_progress:
        movem.l d4-d7,-(sp)
        clr.l   DRAW_ERROR(a6)
        move.w  WIN_ROWS(a6),d4
        subq.w  #1,d4
        moveq   #1,d5
        moveq   #0,d2
        move.w  WIN_COLS(a6),d3
        subq.w  #5,d3
        mulu    #CHAR_W,d3
        moveq   #INK_WHITE,d1
        bsr     window_fill_region
        bsr     window_draw_status
        movem.l (sp)+,d4-d7
        rts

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
        beq.s   .replace
        cmpi.b  #CHOICE_SKIP_ALL,TRANSFER_POLICY(a6)
        beq.s   .skip
        pea     TF_DEST(a4)
        move.l  (sp)+,TRANSFER_NAME(a6)
        clr.b   TRANSFER_CHOICE(a6)
        moveq   #POP_TRANSFER_COLLISION,d0
        bsr     popup_dialog
.wait:
        tst.b   DRAW_PENDING(a6)
        beq.s   .event
        bsr     window_draw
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
        clr.l   TRANSFER_NAME(a6)
        clr.b   POPUP_KIND(a6)
        move.l  d0,-(sp)
        bsr     window_draw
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
        move.l  TRANSFER_ERROR(a6),d0
        or.l    TRANSFER_FAILED(a6),d0
        or.l    TRANSFER_OMIT(a6),d0
        bne.s   .open
        tst.b   TRANSFER_STOP(a6)
        bne.s   .open
        bsr     transfer_report_free
        st      DRAW_PENDING(a6)
        rts
.open:
        move.l  #-1,TRANSFER_PAGE(a6)
        tst.l   TRANSFER_ERROR(a6)
        bne.s   .show
        bsr.s   transfer_next_failure
        move.l  d0,TRANSFER_PAGE(a6)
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
        cmpi.w  #CHOICE_ROW,d5
        beq.s   .upper_choices
        cmpi.w  #CHOICE_ROW+1,d5
        bne.s   .done
        subi.w  #CHOICE_LEFT,d4
        cmpi.w  #10,d4
        blo.s   .skip_all
        subi.w  #CHOICE_MIDDLE-CHOICE_LEFT,d4
        cmpi.w  #8,d4
        bhs.s   .done
.cancel:
        moveq   #CHOICE_CANCEL,d0
        bra.s   .choice
.skip_all:
        moveq   #CHOICE_SKIP_ALL,d0
        bra.s   .choice
.upper_choices:
        subi.w  #CHOICE_LEFT,d4
        cmpi.w  #9,d4
        blo.s   .replace
        subi.w  #CHOICE_MIDDLE-CHOICE_LEFT,d4
        cmpi.w  #13,d4
        blo.s   .replace_all
        subi.w  #CHOICE_RIGHT-CHOICE_MIDDLE,d4
        cmpi.w  #6,d4
        bhs.s   .done
        moveq   #CHOICE_SKIP,d0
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
        cmpi.w  #DIALOG_BUTTONS,d5
        bne.s   .done
        subi.w  #BUTTON_LEFT,d4
        cmpi.w  #BUTTON_WIDTH,d4
        blo.s   .next_page
        subi.w  #BUTTON_RIGHT-BUTTON_LEFT,d4
        cmpi.w  #BUTTON_WIDTH,d4
        bhs.s   .done
.dismiss:
        bsr     transfer_report_free
        clr.b   POPUP_KIND(a6)
        st      DRAW_PENDING(a6)
        rts
.next_page:
        bsr     transfer_next_failure
        tst.l   d0
        bmi.s   .done
        move.l  d0,TRANSFER_PAGE(a6)
        st      DRAW_PENDING(a6)
        rts

;------------------------------------------------------------------------------
; transfer_dialog_draw
; Input: D4/D6 popup origin, D7 dialog kind, A6 state. Output: paints its
; contents. Modifies D0-D5, A0-A2 and CCR. Button locations match the hit
; regions in transfer_dialog_event.
;------------------------------------------------------------------------------
transfer_dialog_draw:
        addq.w  #1,d4
        cmpi.w  #POP_TRANSFER_REPORT,d7
        beq     .report
        lea     transfer_exists(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        movea.l TRANSFER_NAME(a6),a0
        bsr     transfer_dialog_path
        addq.w  #1,d4
        lea     replace_button(pc),a1
        bsr     popup_line
        lea     replace_all_button(pc),a1
        moveq   #CHOICE_MIDDLE,d1
        bsr     transfer_dialog_button
        lea     skip_button(pc),a1
        moveq   #CHOICE_RIGHT,d1
        bsr     transfer_dialog_button
        addq.w  #1,d4
        lea     skip_all_button(pc),a1
        bsr     popup_line
        lea     cancel_button(pc),a1
        moveq   #CHOICE_MIDDLE,d1
        bra     transfer_dialog_button
.report:
        lea     TEXT_BUFFER(a6),a1
        lea     transfer_done_text(pc),a0
        move.w  (a0)+,d0
        bsr     bytes_copy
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
        move.l  TRANSFER_PAGE(a6),d0
        bmi.s   .batch_detail
        bsr     clipboard_item
        movea.l a2,a0
        move.l  CLIP_RECORD_STATUS(a2),d0
        move.l  d0,-(sp)
        cmpi.l  #TRANSFER_PATH_LIMIT,d0
        bne.s   .item_path
        bsr.s   transfer_limit_report_path
.item_path:
        bsr.s   transfer_dialog_path
        addq.w  #1,d4
        move.l  (sp)+,d0
        bsr.s   transfer_dialog_error
        bra.s   .report_buttons
.batch_detail:
        move.l  TRANSFER_ERROR(a6),d0
        beq.s   .cancel_detail
        bsr.s   transfer_dialog_error
        bra.s   .report_buttons
.cancel_detail:
        tst.b   TRANSFER_STOP(a6)
        beq.s   .report_buttons
        lea     transfer_canceled_text(pc),a1
        bsr     popup_line
.report_buttons:
        move.w  POPUP_ROW(a6),d4
        addq.w  #DIALOG_BUTTONS,d4
        bsr     transfer_next_failure
        tst.l   d0
        bmi.s   .done_button
        lea     next_button(pc),a1
        bsr     popup_line
.done_button:
        lea     done_button(pc),a1
        moveq   #BUTTON_RIGHT,d1
        bra.s   transfer_dialog_button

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

;------------------------------------------------------------------------------
; transfer_dialog_path / transfer_dialog_error / transfer_dialog_button
; Input: A0 counted path, D0.L error, or A1 counted button with D1.W
; column offset. D4/D6 specify row and popup column, A6 state. Output:
; prints sanitized path, error or button. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
transfer_dialog_path:
        move.w  (a0)+,d0
        lea     TEXT_BUFFER(a6),a1
        moveq   #PATH_MAX,d1
        bsr     format_name
        bra     popup_buffer

transfer_dialog_error:
        bsr     format_error_reason
        move.l  a0,d1
        beq.s   .number
        movea.l a0,a1
        bra     popup_line
.number:
        lea     TEXT_BUFFER(a6),a1
        lea     error_text(pc),a0
        bsr     format_error_number
        bra     popup_buffer

transfer_dialog_button:
        add.w   d6,d1
        move.w  d4,d2
        bra     window_text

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
        dc.w    9
        dc.b    '[Replace]'
        even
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
