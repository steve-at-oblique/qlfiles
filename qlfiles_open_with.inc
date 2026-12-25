;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_open_with.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Open With layout and input. The association editor owns the draft, the
; program/template pair and the common text editor.
;==============================================================================

WITH_HINT_ROW   equ     WITH_ARGS_ROW+2
WITH_USE_ROW    equ     WITH_HINT_ROW+2
WITH_CHOICE_COL equ     BUTTON_LEFT+10          ; 'Use for ' plus key and ': '
WITH_KEY_LIMIT  equ     FORM_COLS-BUTTON_LEFT-WITH_CHOICE_COL-3*APPS_CHOICE_W+1

;------------------------------------------------------------------------------
; with_click
; Input: D4.W column, D5.W relative row, D6.B Hit or Space, D7.W popup kind,
; A6 form state. Output: dispatch only active cells. Modifies D0-D5, A0-A2
; and CCR. Common title and button hits have already been handled.
;------------------------------------------------------------------------------
with_click:
        cmpi.w  #WITH_PROGRAM_ROW,d5
        bne.s   .args
        moveq   #APPS_FIRST_PATH,d5
        cmpi.w  #FORM_RIGHT_COL,d4
        blo.s   .field
        cmpi.w  #FORM_RIGHT_COL+6,d4
        blo     apps_choose_program
        rts
.args:
        cmpi.w  #WITH_ARGS_ROW,d5
        bne.s   .use
        moveq   #APPS_WITH_LAST,d5
        cmpi.w  #FORM_RIGHT_COL,d4
        blo.s   .field
        cmpi.w  #FORM_RIGHT_COL+7,d4
        blo     apps_clear_program
        rts
.field:
        cmpi.w  #BUTTON_LEFT,d4
        blo.s   .done
        cmpi.w  #APPS_FIELD_COL+WITH_EDIT_COLS,d4
        blo     apps_click_field
.done:
        rts
.use:
        cmpi.w  #WITH_USE_ROW,d5
        bne.s   .done
        bsr.s   with_choice_column
        sub.w   d0,d4
        cmpi.w  #3*APPS_CHOICE_W-1,d4
        bhs.s   .done
        andi.l  #$ffff,d4
        divu    #APPS_CHOICE_W,d4
        bra     apps_select_action

;------------------------------------------------------------------------------
; with_choice_column
; Input: A6 draft key. Output: D0.W relative start of the three choices.
; Modifies D0 and CCR. Long keys occupy their own line so the user always
; sees the whole name before committing a default.
;------------------------------------------------------------------------------
with_choice_column:
        move.w  RULE_DRAFT(a6),d0
        cmpi.w  #WITH_KEY_LIMIT,d0
        bls.s   .inline
        moveq   #0,d0
.inline:
        addi.w  #WITH_CHOICE_COL,d0
        rts

;------------------------------------------------------------------------------
; with_draw
; Input: D4.W top row, D5.W height, D6.W column and A6 state.
; Output: Open With frame and current values. Modifies D0-D5, A0-A2 and CCR.
; The bottom divider gives way to a separate line for long keys.
;------------------------------------------------------------------------------
with_draw:
        lea     with_title(pc),a1
        lea     dialog_open(pc),a2
        bsr     dialog_frame
        bsr     dialog_file
        moveq   #1,d5
        bsr     dialog_outline
        lea     next_button(pc),a1
        moveq   #FORM_RIGHT_COL,d1
        bsr     dialog_label
        addq.w  #WITH_FIELD_STEP,d4
        bsr     dialog_outline
        lea     with_clear(pc),a1
        moveq   #FORM_RIGHT_COL,d1
        bsr     dialog_label
        moveq   #INK_GREEN,d1
        bsr     window_ink
        lea     apps_args(pc),a1
        bsr     popup_line
        subq.w  #WITH_FIELD_STEP,d4
        lea     with_program(pc),a1
        bsr     popup_line
        move.w  POPUP_ROW(a6),d4
        addi.w  #WITH_USE_ROW-1,d4
        cmpi.w  #WITH_KEY_LIMIT,RULE_DRAFT(a6)
        bhi.s   .key
        bsr     dialog_rule
        addq.w  #1,d4
.key:
        lea     with_use(pc),a0
        bsr     file_property_prefix
        lea     RULE_DRAFT(a6),a0
        move.w  (a0)+,d0
        moveq   #MATCH_MAX,d1
        bsr     format_name
        move.b  #':',(a1)+
        bsr     popup_buffer
        bra     with_update

;------------------------------------------------------------------------------
; with_update
; Input: A6 Open With form. Output: refresh field interiors, hint or error
; and the choice marker without touching the browser. Modifies D0-D3,
; A0-A1 and CCR. Also called directly for dialog-only repaint retries.
;------------------------------------------------------------------------------
with_update:
        movem.l d4-d6,-(sp)
        move.w  POPUP_COL(a6),d6
        move.w  POPUP_ROW(a6),d4
        addq.w  #WITH_PROGRAM_ROW,d4
        addq.w  #APPS_INSET,d6
        moveq   #APPS_FIRST_PATH,d5
        bsr     apps_draw_field
        addq.w  #WITH_FIELD_STEP,d4
        moveq   #APPS_WITH_LAST,d5
        bsr     apps_draw_field
        subq.w  #APPS_INSET,d6
        bsr     dialog_white
        addq.w  #WITH_HINT_ROW-WITH_ARGS_ROW,d4
        moveq   #INK_BLACK,d1
        move.w  d6,d2
        addq.w  #BUTTON_LEFT,d2
        mulu    #CHAR_W,d2
        move.w  #(FORM_COLS-4)*CHAR_W,d3
        moveq   #1,d5
        bsr     window_fill_region
        movea.l APPS_MESSAGE(a6),a1
        move.l  a1,d0
        beq.s   .hint
        bsr     popup_line
        bra.s   .choices
.hint:
        lea     with_hint(pc),a1
        moveq   #APPS_FIELD_COL,d1
        bsr     dialog_label
.choices:
        addq.w  #WITH_USE_ROW-WITH_HINT_ROW,d4
        bsr     with_choice_column
        move.w  d0,d1
        lea     with_choices(pc),a0
        bsr     apps_draw_choices
        movem.l (sp)+,d4-d6
        rts

with_title:     dc.w    9
                dc.b    'Open With'
                even
with_program:   dc.w    7
                dc.b    'Program'
                even
with_clear:     dc.w    7
                dc.b    '[Clear]'
                even
with_use:       dc.w    8
                dc.b    'Use for '
with_choices:   dc.w    26
                dc.b    '( ) Once ( ) View ( ) Edit'
with_hint:      dc.w    .end-with_hint-2
                dc.b    '%f = file path (blank = auto)'
.end:
                even
