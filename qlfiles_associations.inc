;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_associations.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Match file actions, expand command arguments and commit shared associations.
;==============================================================================

;------------------------------------------------------------------------------
; association_at / association_clear
; Input: D0.W valid slot number and A6 state (At), or A0 writable rule (Clear).
; Output: A0 rule address. Clear zeroes the entire record, including padding.
; Modifies D0, A0-A1 and CCR. Zeroing also clears absent optional fields.
;------------------------------------------------------------------------------
association_at:
        mulu    #RULE_SIZE,d0
        lea     RULES(a6),a0
        adda.l  d0,a0
        rts

association_clear:
        movea.l a0,a1
        move.w  #RULE_SIZE/4-1,d0
.clear:
        clr.l   (a1)+
        dbra    d0,.clear
        rts

;------------------------------------------------------------------------------
; association_find
; Input: A0 counted match key, A6 preferences. Output: D0.W slot or RULE_COUNT
; if absent. Modifies D0-D3, A0-A1 and CCR. Keys use native name folding.
;------------------------------------------------------------------------------
association_find:
        movem.l d4/a2,-(sp)
        movea.l a0,a2
        moveq   #0,d4
.next:
        cmp.w   RULE_COUNT(a6),d4
        bhs.s   .done
        move.w  d4,d0
        bsr.s   association_at
        movea.l a2,a1
        bsr     counted_name_equal
        tst.l   d0
        beq.s   .done
        addq.w  #1,d4
        bra.s   .next
.done:
        move.l  d4,d0
        movem.l (sp)+,d4/a2
        rts

;------------------------------------------------------------------------------
; association_validate
; Input: A0 rule with bounded strings and action index. Output: D0.L zero
; or ERR_BPAR, RULE_TYPE initialized. Modifies D0-D3, A0-A1 and CCR. Exact
; names start with '='. Numeric keys are canonical decimal, excluding folders.
;------------------------------------------------------------------------------
association_validate:
        move.w  #-1,RULE_TYPE(a0)
        move.w  (a0),d1
        beq     .bad
        move.b  2(a0),d0
        subq.w  #1,d1
        bne.s   .pattern
        cmpi.b  #'*',d0
        bne     .bad
        bra.s   .programs
.pattern:
        cmpi.b  #'=',d0
        beq.s   .programs
        cmpi.w  #NAME_MAX,d1
        bhs     .bad
        cmpi.b  #'_',d0
        beq.s   .programs
        cmpi.b  #'.',d0
        beq.s   .programs
        cmpi.b  #'#',d0
        bne.s   .bad
        lea     3(a0),a1
        cmpi.w  #1,d1
        beq.s   .parse
        cmpi.b  #'0',(a1)
        beq.s   .bad
.parse:
        moveq   #0,d0
.digit:
        moveq   #0,d2
        move.b  (a1)+,d2
        subi.w  #'0',d2
        cmpi.w  #9,d2
        bhi.s   .bad
        mulu    #10,d0
        add.w   d2,d0
        cmpi.w  #TYPE_DIR,d0
        bhs.s   .bad
        subq.w  #1,d1
        bne.s   .digit
        move.w  d0,RULE_TYPE(a0)
.programs:
        move.l  a0,-(sp)
        lea     RULE_VIEWER(a0),a0
        bsr.s   association_check_program
        movea.l (sp)+,a0
        tst.l   d0
        bne.s   .bad
        lea     RULE_EDITOR(a0),a0
        bra.s   association_check_program
.bad:
        moveq   #ERR_BPAR,d0
        rts

;------------------------------------------------------------------------------
; association_check_program
; Input: A0 bounded program/template pair. Output: D0.L zero or ERR_BPAR.
; Modifies D0-D3, A0-A1 and CCR. Blank paths inherit both fields together.
;------------------------------------------------------------------------------
association_check_program:
        tst.w   (a0)
        bne.s   .path
        tst.w   APP_TEMPLATE(a0)
        bne.s   .bad
        bra.s   .ok
.path:
        bsr     clipboard_validate
        tst.l   d0
        bmi.s   .bad
.ok:
        moveq   #0,d0
        rts
.bad:
        moveq   #ERR_BPAR,d0
        rts

;------------------------------------------------------------------------------
; association_apply
; Input: A6 reloaded preferences under config_update's exclusive lock,
; RULE_EXPECT (empty key for insertion), RULE_DRAFT and CONFIG_UPDATE.
; Output: D0.L status. Modifies D0-D3, A0-A1 and CCR. Reject conflicting
; edits even if another instance reordered the table. Other keys survive.
;------------------------------------------------------------------------------
association_apply:
        movem.l d4/a2,-(sp)
        move.w  RULE_COUNT(a6),d4
        lea     RULE_EXPECT(a6),a0
        tst.w   (a0)
        beq.s   .save
        bsr     association_find
        cmp.w   d4,d0
        beq.s   .changed
        move.w  d0,d4
        bsr     association_at
        movea.l a0,a2
        bsr     association_unchanged
        bne.s   .changed
        cmpi.b  #CONFIG_RULE_DELETE,CONFIG_UPDATE(a6)
        bne.s   .save
        subq.w  #1,RULE_COUNT(a6)
        move.w  RULE_COUNT(a6),d0
        sub.w   d4,d0
        mulu    #RULE_SIZE,d0
        lea     RULE_SIZE(a2),a0
        movea.l a2,a1
        bsr     bytes_copy
        bra.s   .ok
.changed:
        move.l  #RULE_CHANGED,d0
        bra.s   .done
.save:
        lea     RULE_DRAFT(a6),a0
        bsr     association_find
        cmp.w   RULE_COUNT(a6),d0
        beq.s   .unique
        cmp.w   d4,d0
        beq.s   .unique
        moveq   #ERR_FEX,d0
        bra.s   .done
.unique:
        cmp.w   RULE_COUNT(a6),d4
        bne.s   .replace
        moveq   #ERR_ORNG,d0
        cmpi.w  #RULE_MAX,d4
        bhs.s   .done
        addq.w  #1,RULE_COUNT(a6)
.replace:
        move.w  d4,d0
        bsr     association_at
        movea.l a0,a1
        lea     RULE_DRAFT(a6),a0
        move.w  #RULE_SIZE,d0
        bsr     bytes_copy
.ok:
        moveq   #0,d0
.done:
        movem.l (sp)+,d4/a2
        rts

;------------------------------------------------------------------------------
; association_unchanged
; Input: A2 reloaded rule, A6 expected snapshot. Output: Z set when equal.
; Modifies D0-D1, A0-A1 and CCR. Compare the actual bytes, including case.
; A shorter edit can leave old text in the unused space after a string.
;------------------------------------------------------------------------------
association_unchanged:
        movem.l d4-d5/a2-a3,-(sp)
        movea.l a2,a3
        move.w  RULE_ACTION(a3),d0
        cmp.w   RULE_EXPECT+RULE_ACTION(a6),d0
        bne.s   .done
        moveq   #4,d5
.field:
        move.w  d5,d0
        bsr     association_field
        movea.l a2,a0
        suba.l  a3,a2
        lea     RULE_EXPECT(a6),a1
        adda.l  a2,a1
        move.w  (a0)+,d1
        cmp.w   (a1)+,d1
        bne.s   .done
        bra.s   .count
.byte:
        cmpm.b  (a0)+,(a1)+
        bne.s   .done
.count:
        dbra    d1,.byte
        dbra    d5,.field
.done:
        movem.l (sp)+,d4-d5/a2-a3
        rts

;------------------------------------------------------------------------------
; association_resolve
; Input: D0.B native type, A6 with the selected leaf in SELECT_NAME.
; Output: FILE_DEFAULT, FILE_VIEWER and FILE_EDITOR for this selection.
; D1.L is zero only if neither a specific nor a fallback rule matched.
; Modifies D0-D3, A0-A1 and CCR. References are borrowed from RULES only
; until the next preferences reload. Never probe a device while matching.
; Priority: exact leaf, longest matching suffix, QDOS type, then fallback.
;------------------------------------------------------------------------------
association_resolve:
        movem.l d4-d7/a2-a4,-(sp)
        andi.w  #$ff,d0
        move.w  d0,d7
        moveq   #0,d5                          ; winning score, type scores one
        suba.l  a3,a3                          ; specific match
        suba.l  a4,a4                          ; fallback
        lea     RULES(a6),a2
        move.w  RULE_COUNT(a6),d6
        bra.s   .count
.next:
        cmpi.b  #'*',2(a2)
        bne.s   .type
        movea.l a2,a4
        bra.s   .advance
.type:
        moveq   #1,d4
        cmp.w   RULE_TYPE(a2),d7
        beq.s   .score
        tst.w   RULE_TYPE(a2)
        bpl.s   .advance
        lea     SELECT_NAME+2(a6),a0
        lea     2(a2),a1
        move.w  (a2),d1
        move.w  SELECT_NAME(a6),d0
        cmpi.b  #'=',(a1)
        bne.s   .suffix
        addq.l  #1,a1
        subq.w  #1,d1
        cmp.w   d1,d0
        bne.s   .advance
        moveq   #MATCH_MAX,d4
        bra.s   .test
.suffix:
        move.w  d1,d4
        sub.w   d1,d0
        blo.s   .advance
        adda.w  d0,a0
.test:
        bsr     name_prefix_equal
        tst.l   d0
        bne.s   .advance
.score:
        cmp.w   d5,d4
        bls.s   .advance
        move.w  d4,d5
        movea.l a2,a3
.advance:
        adda.w  #RULE_SIZE,a2
.count:
        dbra    d6,.next
        clr.l   FILE_MATCH(a6)
        cmpi.w  #1,d5
        bls.s   .paths
        move.l  a3,FILE_MATCH(a6)
.paths:
        clr.l   FILE_VIEWER(a6)
        clr.l   FILE_EDITOR(a6)
        moveq   #FILE_AUTO,d4
        move.l  a4,d0
        beq.s   .specific
        movea.l a4,a2
        bsr.s   .merge
        cmpi.b  #TYPE_EXEC,d7                 ; generic default never masks Run
        bne.s   .specific
        moveq   #FILE_AUTO,d4
.specific:
        move.l  a3,d0
        beq.s   .default
        movea.l a3,a2
        bsr.s   .merge
.default:
        cmpi.b  #FILE_VIEW,d4
        bne.s   .edit
        tst.l   FILE_VIEWER(a6)
        beq.s   .ask
        bra.s   .store
.edit:
        cmpi.b  #FILE_EDIT,d4
        bne.s   .auto
        tst.l   FILE_EDITOR(a6)
        beq.s   .ask
        bra.s   .store
.auto:
        cmpi.b  #FILE_AUTO,d4
        bne.s   .store
        moveq   #FILE_RUN,d4
        cmpi.b  #TYPE_EXEC,d7
        beq.s   .store
.ask:
        moveq   #FILE_ASK,d4
.store:
        move.b  d4,FILE_DEFAULT(a6)
        move.l  a3,d1
        move.l  a4,d0
        or.l    d0,d1
        movem.l (sp)+,d4-d7/a2-a4
        rts
; A2 rule overlays specified paths and returns its default in D4.W.
.merge:
        move.w  RULE_ACTION(a2),d4
        tst.w   RULE_VIEWER(a2)
        beq.s   .editor
        lea     RULE_VIEWER(a2),a0
        move.l  a0,FILE_VIEWER(a6)
.editor:
        tst.w   RULE_EDITOR(a2)
        beq.s   .done
        lea     RULE_EDITOR(a2),a0
        move.l  a0,FILE_EDITOR(a6)
.done:
        rts

;------------------------------------------------------------------------------
; association_expand
; Input: A0 path/template pair, A6 ACTION_PATH with the physical filename.
; Output: D0.L status and A1 counted command in EDIT_NAME. Modifies D0-D3,
; A0-A1 and CCR. Empty template passes the filename alone. Replace %f with
; the full path and %% with one percent. Never launch a truncated command.
;------------------------------------------------------------------------------
association_expand:
        movem.l d4-d5/a2,-(sp)
        lea     APP_TEMPLATE(a0),a2
        move.w  (a2)+,d4
        lea     EDIT_NAME+2(a6),a1
        moveq   #0,d5
        tst.w   d4
        beq.s   .path
.next:
        move.b  (a2)+,d1
        subq.w  #1,d4
        beq.s   .literal
        cmpi.b  #'%',d1
        bne.s   .literal
        cmpi.b  #'f',(a2)
        beq.s   .substitute
        cmpi.b  #'%',(a2)
        bne.s   .literal
        addq.l  #1,a2
        subq.w  #1,d4
.literal:
        addq.w  #1,d5
        cmpi.w  #PARAM_MAX,d5
        bhi.s   .overflow
        move.b  d1,(a1)+
        bra.s   .more
.substitute:
        addq.l  #1,a2
        subq.w  #1,d4
.path:
        lea     ACTION_PATH(a6),a0
        move.w  (a0)+,d0
        add.w   d0,d5
        cmpi.w  #PARAM_MAX,d5
        bhi.s   .overflow
        bsr     bytes_copy
.more:
        tst.w   d4
        bne.s   .next
        lea     EDIT_NAME(a6),a1
        move.w  d5,(a1)
        moveq   #0,d0
        bra.s   .done
.overflow:
        moveq   #ERR_ORNG,d0
.done:
        movem.l (sp)+,d4-d5/a2
        rts

;------------------------------------------------------------------------------
; association_field
; Input: A3 rule, D0.W field index 0..4. Output: A2 counted string, D4.W
; maximum bytes. Modifies D0, D4, A1-A2 and CCR. Shared by JSON and the form.
;------------------------------------------------------------------------------
association_field:
        lsl.w   #2,d0
        lea     .fields(pc),a1
        adda.w  d0,a1
        movea.l a3,a2
        adda.w  (a1)+,a2
        move.w  (a1),d4
        rts
.fields:
        dc.w    0,MATCH_MAX
        dc.w    RULE_VIEWER,PATH_MAX
        dc.w    RULE_VIEWER+APP_TEMPLATE,TEMPLATE_MAX
        dc.w    RULE_EDITOR,PATH_MAX
        dc.w    RULE_EDITOR+APP_TEMPLATE,TEMPLATE_MAX

;------------------------------------------------------------------------------
; association_action_name
; Input: D0.W static action FILE_AUTO..FILE_SAVED. Output: A1 counted label.
; Modifies D0, A1 and CCR. The first four labels are also JSON values.
;------------------------------------------------------------------------------
association_action_name:
        add.w   d0,d0
        lea     .actions(pc),a1
        adda.w  (a1,d0.w),a1
        rts
.actions:
        dc.w    .auto-.actions,.view-.actions,.edit-.actions,.ask-.actions
        dc.w    run_label-.actions,run_params_label-.actions
        dc.w    properties_label-.actions,.with-.actions
        dc.w    cut_label-.actions,copy_label-.actions
        dc.w    rename_label-.actions,delete_label-.actions
        dc.w    .saved-.actions
.saved: dc.w    25
        dc.b    'Run with saved parameters',0
.auto:  dc.w    4
        dc.b    'Auto'
.view:  dc.w    4
        dc.b    'View'
.edit:  dc.w    4
        dc.b    'Edit'
.ask:   dc.w    4
        dc.b    'Menu'
.with:  dc.w    12
        dc.b    'Open With...'

;------------------------------------------------------------------------------
; association_launch
; Input: A0 program/template pair, A6 selected ACTION_PATH. Output: D0.L
; launch status. Modifies D0-D3, A0-A1 and CCR. Keep the selected path for
; error reporting until it is time to open the external application.
;------------------------------------------------------------------------------
association_launch:
        move.l  a0,-(sp)
        moveq   #OPEN_SHARED,d3
        bsr     action_open
        bne.s   .return_path
        bsr     action_close
        bne.s   .return_path
        movea.l (sp),a0
        bsr     association_expand
.return_path:
        movea.l (sp)+,a0
        tst.l   d0
        bne.s   .done
        move.l  a1,-(sp)
        lea     ACTION_PATH(a6),a1
        bsr     transfer_copy_path
        lea     ACTION_PATH(a6),a0
        movea.l (sp)+,a1
        bra     file_launch
.done:
        rts
