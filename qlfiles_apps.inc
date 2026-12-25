;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_apps.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Association editor and one-off application selection. Both forms use the
; standard insertion editor for the active field and stage changes locally.
;==============================================================================

APPS_DEFAULT_ROW equ    10
APPS_FIELD_COL  equ     BUTTON_LEFT+APPS_INSET
APPS_CHOICE_W   equ     9                       ; '( ) Auto ' etc.
APPS_CHOICE_COL equ     FORM_COLS-BUTTON_LEFT-(4*APPS_CHOICE_W-1)
APPS_NUMBER_COL equ     20
APPS_PREV_COL   equ     26
APPS_NEXT_COL   equ     APPS_PREV_COL+4
APPS_NEW_COL    equ     APPS_NEXT_COL+4
APPS_REMOVE_COL equ     APPS_NEW_COL+6
APPS_HELP_COL   equ     BUTTON_LEFT+BUTTON_WIDTH+1
APPS_HELP_WIDTH equ     FORM_RIGHT_COL-APPS_HELP_COL-1
APPS_FIRST_PATH equ     1
APPS_LAST_FIELD equ     4
APPS_WITH_LAST  equ     2
APPS_TAB        equ     9

;------------------------------------------------------------------------------
; apps_manage / apps_page / apps_new / apps_begin
; Input: A6 preferences. Page takes D0.W slot, Begin takes D0.W field.
; Output: draft and snapshot, with focus on the viewer for existing records
; or on the key for new ones.
; Modifies D0-D3, A0-A1 and CCR. Offer the fallback on an empty installation.
;------------------------------------------------------------------------------
apps_manage:
        moveq   #0,d0
        tst.w   RULE_COUNT(a6)
        bne.s   apps_page
        bsr.s   apps_new
        move.w  #1,RULE_DRAFT(a6)
        move.b  #'*',RULE_DRAFT+2(a6)
        moveq   #APPS_FIRST_PATH,d0
        bra     apps_focus

apps_page:
        move.w  d0,APPS_INDEX(a6)
        bsr     association_at
        bsr.s   apps_snapshot
        moveq   #APPS_FIRST_PATH,d0
        bra.s   apps_begin
apps_new:
        move.w  RULE_COUNT(a6),APPS_INDEX(a6)
        clr.w   RULE_EXPECT(a6)
        lea     RULE_DRAFT(a6),a0
        bsr     association_clear
        moveq   #0,d0
apps_begin:
        move.w  d0,-(sp)
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        beq.s   .focus                         ; paging in the same dialog
        moveq   #POP_APPS,d0
        bsr     popup_dialog
.focus:
        move.w  (sp)+,d0
        bra     apps_start_field

;------------------------------------------------------------------------------
; apps_snapshot
; Input: A0 persisted rule, A6 state. Output: independent expected and draft
; copies for editing without holding the settings lock. Modifies D0, A0-A1, CCR.
;------------------------------------------------------------------------------
apps_snapshot:
        lea     RULE_EXPECT(a6),a1
        move.w  #RULE_SIZE,d0
        bsr     bytes_copy
        lea     RULE_EXPECT(a6),a0
        move.w  #RULE_SIZE,d0
        bra     bytes_copy

;------------------------------------------------------------------------------
; apps_open_with
; Input: A2 selected file, A6 resolved selection and ACTION_PATH. Output:
; temporary program form. A saved choice targets the winning filename rule
; or a suggested suffix (exact leaf if none). Type and fallback rules are
; never overwritten by a one-file choice. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
apps_open_with:
        movea.l FILE_MATCH(a6),a0
        move.l  a0,d0
        beq.s   .suggest
        bsr.s   apps_snapshot
        bra.s   .program
.suggest:
        clr.w   RULE_EXPECT(a6)
        lea     RULE_DRAFT(a6),a0
        bsr     association_clear
        lea     ROW_NAME(a2),a0
        moveq   #0,d0
        move.b  ROW_NAME_LEN(a2),d0
        move.w  d0,d1
        subq.w  #1,d1                         ; skip any final separator
.search:
        subq.w  #1,d1
        bmi.s   .exact
        cmpi.b  #'_',(a0,d1.w)
        beq.s   .suffix
        cmpi.b  #'.',(a0,d1.w)
        bne.s   .search
.suffix:
        adda.w  d1,a0
        sub.w   d1,d0
        lea     RULE_DRAFT(a6),a1
        move.w  d0,(a1)+
        bra.s   .key
.exact:
        lea     RULE_DRAFT(a6),a1
        move.w  d0,(a1)+
        addq.w  #1,RULE_DRAFT(a6)
        move.b  #'=',(a1)+
.key:
        bsr     bytes_copy
.program:
        clr.w   RULE_DRAFT+RULE_ACTION(a6)     ; Once, set Viewer or set Editor
        clr.w   APPS_INDEX(a6)
        clr.w   OPEN_PROGRAM(a6)
        clr.w   OPEN_PROGRAM+APP_TEMPLATE(a6)
        moveq   #POP_OPEN_WITH,d0
        bsr     popup_dialog
        moveq   #APPS_FIRST_PATH,d0

;------------------------------------------------------------------------------
; apps_start_field / apps_focus / apps_store
; Input: A6 form state. Focus takes D0.W field number and loads its value
; and limit. Start Field also resets form flags. Store copies the current
; edit buffer into the draft. Modifies D0-D3, A0-A1 and CCR. The active
; field owns EDIT_NAME until focus changes.
;------------------------------------------------------------------------------
apps_start_field:
        clr.b   APPS_DIRTY(a6)
        clr.b   APPS_REMOVING(a6)
        clr.l   APPS_MESSAGE(a6)
apps_focus:
        move.w  d0,APPS_FIELD(a6)
        bsr.s   apps_field_address
        lea     EDIT_NAME(a6),a1
        move.w  (a0),EDIT_CURSOR(a6)
        clr.w   EDIT_FIRST(a6)
        bset    #DRAW_DIALOG_BIT,DRAW_PENDING(a6)
        bra     transfer_copy_path
apps_store:
        move.w  APPS_FIELD(a6),d0
        bsr.s   apps_field_address
        movea.l a0,a1
        lea     EDIT_NAME(a6),a0
        bra     transfer_copy_path

;------------------------------------------------------------------------------
; apps_field_address
; Input: D0.W field number, A6 state. Output: A0 counted field, EDIT_LIMIT.
; Modifies D0, A0-A1 and CCR. Open With borrows the same path/template
; offsets, directing input to its own temporary pair.
;------------------------------------------------------------------------------
apps_field_address:
        movem.l d4/a2-a3,-(sp)
        lea     RULE_DRAFT(a6),a3
        cmpi.b  #POP_OPEN_WITH,POPUP_KIND(a6)
        bne.s   .field
        tst.w   d0
        beq.s   .field
        lea     OPEN_PROGRAM-RULE_VIEWER(a6),a3
.field:
        bsr     association_field
        movea.l a2,a0
        move.w  d4,EDIT_LIMIT(a6)
        movem.l (sp)+,d4/a2-a3
        rts

;------------------------------------------------------------------------------
; apps_event
; Input: D6.B stroke, D7.W form kind, A6 state. Output: handles one event.
; Modifies D0-D7, A0-A2 and CCR. PE can translate Space/Return to Hit/Do.
;------------------------------------------------------------------------------
apps_event:
        cmpi.b  #KEY_ESCAPE,d6
        beq     popup_close
        cmpi.b  #KEY_HIT,d6
        bne.s   .return
        bsr     dialog_edit_hit
        bne     apps_click
.return:
        cmpi.b  #KEY_DO,d6
        bne.s   .key
        moveq   #1,d1
        bsr     window_keyrow
        btst    #0,d1
        beq.s   .done
        moveq   #KEY_ENTER,d6
.key:
        cmpi.b  #KEY_ENTER,d6
        beq     apps_submit
        cmpi.b  #KEY_UP,d6
        beq.s   .move
        cmpi.b  #KEY_DOWN,d6
        beq.s   .move
        cmpi.b  #APPS_TAB,d6
        beq.s   .move
        bra.s   apps_edit_key
.move:
        bsr     apps_store
        moveq   #0,d1
        moveq   #APPS_LAST_FIELD,d2
        cmpi.w  #POP_APPS,d7
        beq.s   .step
        moveq   #APPS_FIRST_PATH,d1
        moveq   #APPS_WITH_LAST,d2
.step:
        move.w  APPS_FIELD(a6),d0
        cmpi.b  #KEY_UP,d6
        beq.s   .up
        addq.w  #1,d0
        cmp.w   d2,d0
        bls     apps_focus
        move.w  d1,d0
        bra     apps_focus
.up:
        subq.w  #1,d0
        cmp.w   d1,d0
        bge     apps_focus
        move.w  d2,d0
        bra     apps_focus
.done:
        rts

;------------------------------------------------------------------------------
; apps_edit_key
; Input: D6.B key, A6 active draft. Output: edit field and update dirty
; state and message. Modifies D0-D2, D4, A0-A1 and CCR.
;------------------------------------------------------------------------------
apps_edit_key:
        move.w  EDIT_NAME(a6),d4
        bsr     popup_edit_key
        cmp.w   EDIT_NAME(a6),d4
        beq.s   .done
        st      APPS_DIRTY(a6)
        tst.l   APPS_MESSAGE(a6)
        bne     apps_reset_message
.done:
        rts

;------------------------------------------------------------------------------
; apps_click
; Input: D4.W column, D5.W row, D6.B Hit or Space, D7.W form, A6 draft.
; Output: position the caret, choose an action, navigate rules or invoke a
; button. Modifies D0-D5, A0-A2 and CCR. Ignore mouse clicks outside the form.
;------------------------------------------------------------------------------
apps_click:
        cmpi.w  #FORM_COLS,d4
        bhs.s   .done
        cmpi.w  #FORM_ROWS,d5
        bhs.s   .done
        bsr     dialog_button
        bmi     popup_close
        bne     apps_submit
        cmpi.w  #POP_OPEN_WITH,d7
        beq     with_click
        cmpi.w  #APPS_DEFAULT_ROW,d5
        beq.s   .choice
        tst.w   d5
        beq     apps_navigation
        cmpi.w  #BUTTON_LEFT,d4
        blo.s   .done
        cmpi.w  #APPS_FIELD_COL+APPS_EDIT_COLS,d4
        bhs.s   .done
        lea     apps_field_rows(pc),a0
        moveq   #APPS_LAST_FIELD,d0
.find:
        cmp.b   (a0,d0.w),d5
        beq.s   .field
        dbra    d0,.find
.done:
        cmpi.b  #' ',d6
        beq.s   apps_edit_key
        rts
.field:
        move.w  d0,d5
        bra     apps_click_field
.choice:
        subi.w  #APPS_CHOICE_COL,d4
        cmpi.w  #APPS_CHOICE_W*4-1,d4
        bhs.s   .done
        andi.l  #$ffff,d4
        divu    #APPS_CHOICE_W,d4

;------------------------------------------------------------------------------
; apps_select_action
; Input: D4.W default or Open With role, A6 draft. Output: selection saved
; in the draft, confirmation cleared. Modifies A0 and CCR.
;------------------------------------------------------------------------------
apps_select_action:
        move.w  d4,RULE_DRAFT+RULE_ACTION(a6)
        st      APPS_DIRTY(a6)
        bra     apps_reset_message

;------------------------------------------------------------------------------
; apps_click_field
; Input: D4.W dialog column, D5.W field index, D6.B Hit or Space, A6 form.
; Output: select the field and place the caret, or type Space in the active
; field. Clicking a label keeps the initial end position.
; Modifies D0-D4, A0-A1 and CCR.
;------------------------------------------------------------------------------
apps_click_field:
        cmp.w   APPS_FIELD(a6),d5
        bne.s   .focus
        cmpi.b  #' ',d6
        beq     apps_edit_key
        bra.s   .caret
.focus:
        bsr     apps_store
        move.w  d5,d0
        bsr     apps_focus
.caret:
        subi.w  #APPS_FIELD_COL,d4
        bsr     popup_edit_width
        cmp.w   d0,d4
        bhs.s   .done
        add.w   EDIT_FIRST(a6),d4
        cmp.w   EDIT_NAME(a6),d4
        bls.s   .place
        move.w  EDIT_NAME(a6),d4
.place:
        move.w  d4,EDIT_CURSOR(a6)
        bset    #DRAW_FIELD_BIT,DRAW_PENDING(a6)
.done:
        rts

;------------------------------------------------------------------------------
; apps_navigation
; Input: D4.W click column, D7.W form kind, A6 state. Output: previous/next
; rule, new draft, or confirmed removal. Modifies D0-D4, A0-A1 and CCR.
; Guard unsaved edits and require a second click before removing a rule.
;------------------------------------------------------------------------------
apps_navigation:
        cmpi.w  #APPS_PREV_COL,d4
        blo.s   .done
        cmpi.w  #APPS_REMOVE_COL+8,d4
        bhs.s   .done
        ; Leave the gaps between adjacent title buttons inactive.
        cmpi.w  #APPS_NEXT_COL-1,d4
        beq.s   .done
        cmpi.w  #APPS_NEW_COL-1,d4
        beq.s   .done
        cmpi.w  #APPS_REMOVE_COL-1,d4
        bne.s   .button
.done:
        rts
.button:
        tst.b   APPS_DIRTY(a6)
        bne.s   .dirty
        cmpi.w  #APPS_REMOVE_COL,d4
        bhs.s   .remove
        cmpi.w  #APPS_NEW_COL,d4
        bhs     apps_new
        move.w  APPS_INDEX(a6),d0
        cmpi.w  #APPS_NEXT_COL,d4
        bhs.s   .next
        subq.w  #1,d0
        cmp.w   RULE_COUNT(a6),d0
        blo     apps_page
        move.w  RULE_COUNT(a6),d0
        subq.w  #1,d0
        bpl     apps_page
        rts
.next:
        addq.w  #1,d0
        cmp.w   RULE_COUNT(a6),d0
        blo     apps_page
        bra     apps_manage
.dirty:
        lea     apps_unsaved(pc),a0
        bra     apps_message
.remove:
        tst.w   RULE_EXPECT(a6)
        beq.s   .done
        tst.b   APPS_REMOVING(a6)
        bne.s   .delete
        st      APPS_REMOVING(a6)
        lea     apps_confirm(pc),a0
        bra     apps_message
.delete:
        moveq   #CONFIG_RULE_DELETE,d0
        bra     apps_save

;------------------------------------------------------------------------------
; apps_clear_program / apps_choose_program / apps_focus_program
; Input: A6 Open With. Output: blank manual entry or next configured pair
; with Program focused. Modifies D0-D3, A0-A1 and CCR. Visit each pair once
; per cycle, skipping empty roles and wrapping through the table.
;------------------------------------------------------------------------------
apps_clear_program:
        clr.w   OPEN_PROGRAM(a6)
        clr.w   OPEN_PROGRAM+APP_TEMPLATE(a6)
        bra.s   apps_focus_program
apps_choose_program:
        move.w  RULE_COUNT(a6),d3
        add.w   d3,d3
        beq.s   .missing
        move.w  d3,d2
.next:
        move.w  APPS_INDEX(a6),d0
        addq.w  #1,APPS_INDEX(a6)
        cmp.w   APPS_INDEX(a6),d2
        bhi.s   .slot
        clr.w   APPS_INDEX(a6)
.slot:
        lsr.w   #1,d0
        bcs.s   .editor
        bsr     association_at
        lea     RULE_VIEWER(a0),a0
        bra.s   .check
.editor:
        bsr     association_at
        lea     RULE_EDITOR(a0),a0
.check:
        tst.w   (a0)
        bne.s   .found
        subq.w  #1,d3
        bne.s   .next
.missing:
        lea     apps_no_choices(pc),a0
        bra     apps_message
.found:
        lea     OPEN_PROGRAM(a6),a1
        moveq   #PROGRAM_SIZE,d0
        bsr     bytes_copy
apps_focus_program:
        bsr     apps_reset_message
        moveq   #APPS_FIRST_PATH,d0
        bra     apps_focus

;------------------------------------------------------------------------------
; apps_submit / apps_save
; Input: A6 draft, D7.W form kind. Save takes D0.B config operation.
; Output: save a rule, or launch the one-off choice and optionally save it
; after activation. Modifies D0-D3, A0-A2 and CCR. The lock is acquired
; only during the settings update. A failed launch leaves defaults intact.
;------------------------------------------------------------------------------
apps_submit:
        bsr     apps_store
        cmpi.w  #POP_OPEN_WITH,d7
        beq.s   .with
        lea     RULE_DRAFT(a6),a0
        bsr     association_validate
        tst.l   d0
        bne.s   .invalid
        move.w  RULE_DRAFT+RULE_ACTION(a6),d0
        moveq   #RULE_VIEWER,d1
        cmpi.w  #FILE_VIEW,d0
        beq.s   .role
        cmpi.w  #FILE_EDIT,d0
        bne     .save
        move.w  #RULE_EDITOR,d1
.role:
        lea     RULE_DRAFT(a6),a0
        tst.w   (a0,d1.w)
        bne     .save
        ; The selected role may inherit a configured fallback program.
        cmpi.b  #'*',2(a0)
        beq.s   .need_path
        tst.w   RULE_EXPECT(a6)
        beq.s   .fallback
        cmpi.b  #'*',RULE_EXPECT+2(a6)
        beq.s   .need_path                    ; renaming the fallback itself
.fallback:
        move.w  d1,-(sp)
        lea     apps_fallback(pc),a0
        bsr     association_find
        move.w  (sp)+,d1
        cmp.w   RULE_COUNT(a6),d0
        beq.s   .need_path
        bsr     association_at
        tst.w   (a0,d1.w)
        bne     .save
.need_path:
        lea     apps_need_path(pc),a0
        bra     apps_message
.invalid:
        lea     apps_invalid(pc),a0
        bra     apps_message
.with:
        lea     OPEN_PROGRAM(a6),a0
        tst.w   (a0)
        beq.s   .need_path
        bsr     association_check_program
        tst.l   d0
        bne.s   .invalid
        lea     RULE_DRAFT(a6),a0
        bsr     association_validate
        tst.l   d0
        bne.s   .invalid
        bsr     popup_close
        lea     OPEN_PROGRAM(a6),a0
        bsr     association_launch
        tst.l   d0
        bne     file_launch_result
        move.w  RULE_DRAFT+RULE_ACTION(a6),d0
        beq.s   .done
        lea     RULE_DRAFT+RULE_VIEWER(a6),a1
        cmpi.w  #FILE_VIEW,d0
        beq.s   .copy
        lea     RULE_DRAFT+RULE_EDITOR(a6),a1
.copy:
        lea     OPEN_PROGRAM(a6),a0
        moveq   #PROGRAM_SIZE,d0
        bsr     bytes_copy
.save:
        moveq   #CONFIG_RULE_SAVE,d0
        bra.s   apps_save
.done:
        rts

apps_save:
        clr.b   APPS_REMOVING(a6)
        bsr     config_update
        cmpi.w  #POP_OPEN_WITH,d7
        beq.s   .done                          ; closed before launch, status in footer
        tst.l   d0
        beq     popup_close
        lea     apps_duplicate(pc),a0
        cmpi.l  #ERR_FEX,d0
        beq.s   apps_message
        lea     apps_full(pc),a0
        cmpi.l  #ERR_ORNG,d0
        beq.s   apps_message
        lea     apps_conflict(pc),a0
        cmpi.l  #RULE_CHANGED,d0
        beq.s   apps_message
        lea     error_config_invalid(pc),a0
        cmpi.l  #CONFIG_INVALID,d0
        beq.s   apps_message
        lea     apps_save_failed(pc),a0
        bra.s   apps_message
.done:
        rts

;------------------------------------------------------------------------------
; apps_reset_message / apps_message
; Input: A6 form state. Message takes A0 counted static text. Output: update
; the form and request a repaint. Modifies A0 and CCR.
;------------------------------------------------------------------------------
apps_reset_message:
        clr.b   APPS_REMOVING(a6)
        suba.l  a0,a0
apps_message:
        move.l  a0,APPS_MESSAGE(a6)
        bset    #DRAW_DIALOG_BIT,DRAW_PENDING(a6)
        rts

;------------------------------------------------------------------------------
; apps_field_row
; Input: D0.W field index, A6 state. Output: D4.W absolute field row.
; Modifies D4, A0 and CCR. Drawing, clicks and caret-only paints all use
; the same row table. Each executable shares its outline with its Args.
;------------------------------------------------------------------------------
apps_field_row:
        lea     apps_field_rows(pc),a0
        moveq   #0,d4
        move.b  (a0,d0.w),d4
        add.w   POPUP_ROW(a6),d4
        rts
apps_field_rows:
        dc.b    2,4,5,7,8
        even

;------------------------------------------------------------------------------
; apps_draw
; Input: D4.W top row, D5.W height, D6.W column and A6 form state.
; Output: static labels, field groups and controls, then current values.
; Modifies D0-D5, A0-A2 and CCR.
;------------------------------------------------------------------------------
apps_draw:
        lea     apps_title(pc),a1
        lea     dialog_ok(pc),a2
        bsr     dialog_frame
        moveq   #INK_GREEN,d1
        bsr     window_ink
        moveq   #0,d0
        bsr.s   apps_field_row
        moveq   #1,d5
        bsr     dialog_outline
        lea     apps_match(pc),a1
        bsr     popup_line
        moveq   #1,d0
        lea     apps_viewer(pc),a2
        bsr.s   .pair
        moveq   #3,d0
        lea     apps_editor(pc),a2
        bsr.s   .pair
        addq.w  #1,d4
        bsr     dialog_rule
        addq.w  #1,d4
        lea     apps_double_click(pc),a1
        bsr     popup_line
        bra.s   apps_update
; D0.W path field index, A2 role label. Return D4.W at the arguments row.
.pair:
        bsr     apps_field_row
        moveq   #2,d5
        bsr     dialog_outline
        movea.l a2,a1
        bsr     popup_line
        addq.w  #1,d4
        lea     apps_args(pc),a1
        moveq   #4,d1
        bra     dialog_label

;------------------------------------------------------------------------------
; apps_update
; Input: A6 rule draft and active field. Output: update the current page,
; radio choices and contextual help without repainting the browser, frame
; or buttons. Modifies D0-D3, A0-A1 and CCR. Preserve the caller's retry mask.
;------------------------------------------------------------------------------
apps_update:
        movem.l d4-d6,-(sp)
        move.w  POPUP_COL(a6),d6
        move.w  POPUP_ROW(a6),d4
        bsr     apps_page_label
        addq.w  #APPS_INSET,d6
        moveq   #0,d5
.next:
        move.w  d5,d0
        bsr     apps_field_row
        bsr     apps_draw_field
        addq.w  #1,d5
        cmpi.w  #APPS_LAST_FIELD,d5
        bls.s   .next
        subq.w  #APPS_INSET,d6
        bsr     dialog_white
        move.w  POPUP_ROW(a6),d4
        addi.w  #APPS_DEFAULT_ROW,d4
        lea     apps_choices(pc),a0
        moveq   #APPS_CHOICE_COL,d1
        bsr     apps_draw_choices
        addq.w  #FORM_ROWS-FORM_FOOT_ROWS-APPS_DEFAULT_ROW,d4
        moveq   #INK_BLACK,d1
        move.w  d6,d2
        addi.w  #APPS_HELP_COL,d2
        mulu    #CHAR_W,d2
        move.w  #APPS_HELP_WIDTH*CHAR_W,d3
        moveq   #1,d5
        bsr     window_fill_region
        movea.l APPS_MESSAGE(a6),a1
        move.l  a1,d0
        bne.s   .help
        lea     apps_help(pc),a1
        move.w  APPS_FIELD(a6),d0
        beq.s   .help
        btst    #0,d0
        bne.s   .help
        lea     apps_template_help(pc),a1
.help:
        moveq   #APPS_HELP_WIDTH,d1
        sub.w   (a1),d1
        lsr.w   #1,d1
        addi.w  #APPS_HELP_COL,d1
        bsr     dialog_label
        movem.l (sp)+,d4-d6
        rts

;------------------------------------------------------------------------------
; apps_page_label
; Input: D4.W title row, D6.W dialog column, A6 rule snapshot. Output: rule
; position and paging controls in the title strip. Overwrite the whole span
; when moving from two digits to one or hiding Remove on a new rule.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
apps_page_label:
        bsr     dialog_inverse
        lea     TEXT_BUFFER(a6),a1
        tst.w   RULE_EXPECT(a6)
        beq.s   .new
        moveq   #0,d0
        move.w  APPS_INDEX(a6),d0
        ; A failed save can leave a draft open after the shared table
        ; shrank or failed validation. Never display a position like 1/0.
        cmp.w   RULE_COUNT(a6),d0
        bhs.s   .draft
        addq.w  #1,d0
        bsr     format_uint
        move.b  #'/',(a1)+
        moveq   #0,d0
        move.w  RULE_COUNT(a6),d0
        bsr     format_uint
        bra.s   .pad
.draft:
        lea     apps_draft_text(pc),a0
        bra.s   .label
.new:
        lea     apps_new_text(pc),a0
.label:
        bsr     file_property_prefix
.pad:
        lea     TEXT_BUFFER+APPS_PREV_COL-APPS_NUMBER_COL(a6),a0
.space:
        move.b  #' ',(a1)+
        cmpa.l  a0,a1
        blo.s   .space
        lea     apps_controls(pc),a0
        move.w  (a0)+,d0
        bsr     bytes_copy
        lea     apps_remove(pc),a0
        tst.w   RULE_EXPECT(a6)
        bne.s   .copy
        lea     apps_blank(pc),a0
.copy:
        moveq   #8,d0
        bsr     bytes_copy
        lea     TEXT_BUFFER(a6),a1
        moveq   #APPS_REMOVE_COL+8-APPS_NUMBER_COL,d3
        move.w  d6,d1
        addi.w  #APPS_NUMBER_COL,d1
        move.w  d4,d2
        bra     window_write

;------------------------------------------------------------------------------
; apps_draw_choices
; Input: A0 counted radio labels, D1.W first column, D4.W row, D6.W origin,
; A6 draft. Output: complete radio group with one selected marker.
; Modifies D0-D3, A0-A1 and CCR. Both forms use the same option spacing.
;------------------------------------------------------------------------------
apps_draw_choices:
        move.w  d1,-(sp)
        bsr     file_property_prefix
        move.w  RULE_DRAFT+RULE_ACTION(a6),d0
        mulu    #APPS_CHOICE_W,d0
        lea     TEXT_BUFFER+1(a6),a0
        move.b  #'*',(a0,d0.w)
        move.w  (sp)+,d1
        bra     dialog_buffer

;------------------------------------------------------------------------------
; apps_draw_field
; Input: D4.W row, D5.W field index, D6.W inset origin, A6 form.
; Output: field with green caret or a clipped preview. Modifies D0-D3,
; A0-A1 and CCR. Inactive fields must not change the active input limit.
;------------------------------------------------------------------------------
apps_draw_field:
        cmp.w   APPS_FIELD(a6),d5
        beq     popup_draw_edit
        move.w  d6,d2
        addq.w  #BUTTON_LEFT,d2
        mulu    #CHAR_W,d2
        bsr     popup_edit_width
        mulu    #CHAR_W,d0
        move.w  d0,d3
        bsr     window_stripe
        moveq   #INK_WHITE,d1
        bsr     window_ink
        move.w  EDIT_LIMIT(a6),-(sp)
        move.w  d5,d0
        bsr     apps_field_address
        move.w  (sp)+,EDIT_LIMIT(a6)
        move.w  (a0)+,d0
        beq.s   .done
        move.w  d0,d2
        bsr     popup_edit_width
        move.w  d0,d1
        move.w  d2,d0
        lea     TEXT_BUFFER(a6),a1
        bsr     format_name
        bra     popup_buffer
.done:
        rts

apps_match:     dc.w    5
                dc.b    'Match',0
apps_viewer:    dc.w    6
                dc.b    'Viewer'
apps_editor:    dc.w    6
                dc.b    'Editor'
apps_args:      dc.w    4
                dc.b    'Args'
apps_double_click:
                dc.w    12
                dc.b    'Double-click'
apps_fallback:  dc.w    1
                dc.b    '*',0
apps_title:     dc.w    17
                dc.b    'File associations',0
apps_new_text:  dc.w    3
                dc.b    'New',0
apps_draft_text: dc.w   5
                dc.b    'Draft',0
apps_controls:  dc.w    APPS_REMOVE_COL-APPS_PREV_COL
                dc.b    '[<] [>] [New] '
apps_remove:    dc.b    '[Remove]'
apps_blank:     dc.b    '        '
apps_choices:   dc.w    4*APPS_CHOICE_W-1
                dc.b    '( ) Auto ( ) View ( ) Edit ( ) Menu',0
apps_help:      dc.w    .end-apps_help-2
                dc.b    'e.g. _txt .txt =fname #0 *'
.end:
                even
apps_template_help:
                dc.w    .end-apps_template_help-2
                dc.b    '%f = path (blank passes path)'
.end:
                even
apps_no_choices:
        dc.w    .end-apps_no_choices-2
        dc.b    'No saved apps. Enter an executable path.'
.end:
        even
apps_unsaved:
        dc.w    .end-apps_unsaved-2
        dc.b    'Save or cancel changes first.'
.end:
        even
apps_confirm:
        dc.w    .end-apps_confirm-2
        dc.b    'Click Remove again to confirm.'
.end:
        even
apps_invalid:
        dc.w    .end-apps_invalid-2
        dc.b    'Check match, paths and args.'
.end:
        even
apps_need_path:
        dc.w    .end-apps_need_path-2
        dc.b    'Enter a full program path.'
.end:
        even
apps_duplicate:
        dc.w    .end-apps_duplicate-2
        dc.b    'Match exists. Edit its rule.'
.end:
        even
apps_full:
        dc.w    .end-apps_full-2
        dc.b    'Limit of 16 rules reached.'
.end:
        even
apps_conflict:
        dc.w    .end-apps_conflict-2
        dc.b    'Rule changed. Reopen Apps.'
.end:
        even
apps_save_failed:
        dc.w    .end-apps_save_failed-2
        dc.b    'Save failed. See status bar.'
.end:
        even
