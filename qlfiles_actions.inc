;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_actions.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Same-directory filesystem operations. OPEN, RNAM, DELF and close handling
; follow the QLbits file commands.
;==============================================================================

;------------------------------------------------------------------------------
; app_reload
; Input: A6 state. Output: D0.L status. Modifies D0-D3, A0-A1 and CCR.
; Refreshes the current directory and clamps the previous scroll position.
;------------------------------------------------------------------------------
app_reload:
        move.w  CURRENT_PATH(a6),d0
        beq.s   .done
        addq.w  #2,d0
        lea     CURRENT_PATH(a6),a0
        lea     NEXT_PATH(a6),a1
        bsr     bytes_copy
        move.l  LIST_FIRST(a6),-(sp)
        bsr     app_load_same_device
        move.l  (sp)+,d1
        tst.l   d0
        bne.s   .done
        move.l  d1,d0
        bsr     window_scroll_list
        moveq   #0,d0
.done:
        rts

;------------------------------------------------------------------------------
; action_delete
; Input: A6 state with confirmed selection. Output: refreshed list and, if
; needed, a paged failure report. Modifies D0-D3, A0-A1 and CCR.
; Each selected row is attempted once. Failed rows retain their negative
; result, so no allocation is needed to report every failure.
;------------------------------------------------------------------------------
action_delete:
        movem.l d4/a2,-(sp)
        clr.b   POPUP_KIND(a6)
        st      LIST_STALE(a6)
        moveq   #0,d4
.next:
        move.l  d4,d0
        bsr     directory_row_at
        move.l  a2,d0
        beq.s   .refresh
        tst.l   ROW_PICK(a2)
        ble.s   .advance
        bsr.s   action_delete_row
        move.l  d0,ROW_PICK(a2)
        beq.s   .advance
        addq.l  #1,FAIL_COUNT(a6)
.advance:
        addq.l  #1,d4
        bra.s   .next
.refresh:
        clr.l   SELECT_COUNT(a6)
        clr.l   SELECT_ANCHOR(a6)
        bsr.s   app_reload
        tst.l   FAIL_COUNT(a6)
        beq.s   .done
        move.l  #-1,FAIL_INDEX(a6)
        clr.l   FAIL_NUMBER(a6)
        bsr     action_next_failure
        moveq   #POP_DELETE_ERRORS,d0
        bsr     popup_dialog
.done:
        movem.l (sp)+,d4/a2
        rts

;------------------------------------------------------------------------------
; action_delete_row
; Input: A2 selected row, A6 state. Output: D0.L QDOS status or
; DELETE_NOT_EMPTY when the directory contains live entries. Modifies D0-D3,
; A0-A1 and CCR. Confirm existence because some drivers accept DELF on a
; missing file. The device makes the final decision after the empty check.
;------------------------------------------------------------------------------
action_delete_row:
        bsr     action_row_path
        lea     ACTION_PATH(a6),a0
        cmpi.b  #TYPE_DIR,ROW_TYPE(a2)
        beq.s   .check_dir
        lea     DIR_BUFFER(a6),a1
        moveq   #HDR_NAME,d2
        bsr     directory_read_header
        tst.l   d0
        bne.s   .done
        cmpi.w  #HDR_TYPE+1,d1
        blo.s   .missing
        cmpi.b  #TYPE_DIR,DIR_BUFFER+HDR_TYPE(a6)
        beq.s   .missing
        bra.s   .delete
.check_dir:
        lea     NEXT_PATH(a6),a1
        move.w  (a0),d0
        addq.w  #2,d0
        bsr     bytes_copy
        move.b  #'_',(a1)
        addq.w  #1,NEXT_PATH(a6)
        move.b  ROOT_LENGTH(a6),NEXT_ROOT(a6)
        bsr     directory_scan
        tst.l   d0
        bne.s   .done
        move.l  a2,-(sp)
        lea     NEXT_LIST(a6),a2
        move.w  LIST_DIRS+VEC_COUNT(a2),d0
        or.w    LIST_FILES+VEC_COUNT(a2),d0
        move.w  d0,-(sp)
        bsr     directory_free
        move.w  (sp)+,d1
        movea.l (sp)+,a2
        tst.w   d1
        bne.s   .not_empty
.delete:
        lea     ACTION_PATH(a6),a0
        moveq   #IOA_DELF,d0
        trap    #2
.done:
        rts
.missing:
        moveq   #ERR_FDNF,d0
        rts
.not_empty:
        move.l  #DELETE_NOT_EMPTY,d0
        rts

;------------------------------------------------------------------------------
; action_failure_row / action_next_failure
; Input: A6 state. Output: A2 reported row. Next advances FAIL_INDEX and
; FAIL_NUMBER to the next error. Modifies D0-D1, A2 and CCR. If the reload
; failed, the old rows still belong to CURRENT_LIST.
;------------------------------------------------------------------------------
action_failure_row:
        move.l  FAIL_INDEX(a6),d0
        lea     FAIL_LIST(a6),a2
        tst.l   LIST_DIRS+VEC_DATA(a2)
        bne.s   .find
        tst.l   LIST_FILES+VEC_DATA(a2)
        bne.s   .find
        lea     CURRENT_LIST(a6),a2
.find:
        bra     directory_list_row

action_next_failure:
        addq.l  #1,FAIL_INDEX(a6)
        bsr.s   action_failure_row
        tst.l   ROW_PICK(a2)
        bpl.s   action_next_failure
        addq.l  #1,FAIL_NUMBER(a6)
        rts

;------------------------------------------------------------------------------
; action_report_close
; Input: A6 state. Output: releases retained failure rows and resets report.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
action_report_close:
        move.l  a2,-(sp)
        clr.l   FAIL_COUNT(a6)
        lea     FAIL_LIST(a6),a2
        bsr     directory_free
        tst.b   LIST_STALE(a6)
        beq.s   .done
        bsr     selection_clear
.done:
        movea.l (sp)+,a2
        rts

;------------------------------------------------------------------------------
; action_named
; Input: A6 state, POPUP_KIND is POP_RENAME or POP_NEW_FOLDER, EDIT_NAME
; contains the new leaf. Output: refreshed list or a named error report.
; Modifies D0-D3, A0-A1 and CCR. Consumes the dialog.
;------------------------------------------------------------------------------
action_named:
        movem.l d4/a2,-(sp)
        move.b  POPUP_KIND(a6),d4
        clr.b   POPUP_KIND(a6)
        bsr     action_check_name
        tst.l   d0
        bne.s   .error
        st      LIST_STALE(a6)
        cmpi.b  #POP_RENAME,d4
        beq.s   .rename
        lea     ACTION_PATH(a6),a1
        bsr     action_edit_path
        bsr     action_make_dir
        bra.s   .refresh
.rename:
        lea     RENAME_PATH(a6),a1
        bsr     action_edit_path
        bsr     action_rename
.refresh:
        move.l  d0,ACTION_ERROR(a6)
        bsr     app_reload
        move.l  ACTION_ERROR(a6),d0
        beq.s   .done
.error:
        move.l  d0,ACTION_ERROR(a6)
        moveq   #POP_FOLDER_ERROR,d0
        cmpi.b  #POP_RENAME,d4
        bne.s   .report
        moveq   #POP_RENAME_ERROR,d0
.report:
        bsr     popup_dialog
.done:
        movem.l (sp)+,d4/a2
        rts

;------------------------------------------------------------------------------
; action_row_path / action_edit_path / action_join_path
; Input: A6 state. Row uses A2 as source and writes ACTION_PATH. Edit uses
; EDIT_NAME and A1 destination. Join uses A0 leaf, D2.W byte count and A1
; destination. Output: counted physical path. Modifies D0-D2, A0-A1 and CCR.
; Callers supply a nonempty cached or validated leaf.
;------------------------------------------------------------------------------
action_row_path:
        moveq   #0,d2
        move.b  ROW_NAME_LEN(a2),d2
        lea     ROW_NAME(a2),a0
        lea     ACTION_PATH(a6),a1
        bra.s   action_join_path

action_edit_path:
        move.w  EDIT_NAME(a6),d2
        lea     EDIT_NAME+2(a6),a0

action_join_path:
        move.l  a0,-(sp)
        lea     CURRENT_PATH(a6),a0
        move.w  (a0)+,d0
        move.w  d0,d1
        add.w   d2,d1
        move.w  d1,(a1)+
        bsr     bytes_copy
        movea.l (sp)+,a0
        move.w  d2,d0
        bra     bytes_copy

;------------------------------------------------------------------------------
; action_check_name
; Input: A6 state and POP_RENAME or POP_NEW_FOLDER in D4.B. Output: D0.L
; status. Modifies D0-D3, A0-A1 and CCR. Native '_' prefixes can redirect a
; rename into an existing folder or make MAKE_DIR absorb existing entries.
; Reject those cases to keep the operation local to the intended leaf.
;------------------------------------------------------------------------------
action_check_name:
        movem.l d5-d7/a2,-(sp)
        move.w  EDIT_NAME(a6),d5
        beq.s   .invalid
        cmp.w   EDIT_LIMIT(a6),d5
        bhi.s   .invalid
        lea     EDIT_NAME+2(a6),a0
        cmpi.b  #'.',(a0)
        bne.s   .characters
        cmpi.w  #1,d5
        beq.s   .invalid
        cmpi.w  #2,d5
        bne.s   .characters
        cmpi.b  #'.',1(a0)
        beq.s   .invalid
.characters:
        move.w  d5,d0
.character:
        move.b  (a0)+,d1
        cmpi.b  #'/',d1
        beq.s   .invalid
        cmpi.b  #92,d1                         ; backslash on host devices
        beq.s   .invalid
        subq.w  #1,d0
        bne.s   .character
        moveq   #0,d6
.next:
        move.l  d6,d0
        bsr     directory_row_at
        move.l  a2,d0
        beq.s   .valid
        moveq   #0,d7
        move.b  ROW_NAME_LEN(a2),d7
        cmp.w   d5,d7
        bhs.s   .maybe_adopt
        cmpi.b  #TYPE_DIR,ROW_TYPE(a2)
        bne.s   .advance
        lea     EDIT_NAME+2(a6),a0
        cmpi.b  #'_',(a0,d7.w)
        bne.s   .advance
        move.w  d7,d1
        lea     ROW_NAME(a2),a1
        bsr     name_prefix_equal
        tst.l   d0
        bne.s   .advance
.invalid:
        moveq   #ERR_INAM,d0
        bra.s   .done
.maybe_adopt:
        cmpi.b  #POP_NEW_FOLDER,d4
        bne.s   .advance
        cmp.w   d5,d7
        beq.s   .advance                       ; OPEN_NEW reports exact clashes
        lea     ROW_NAME(a2),a1
        cmpi.b  #'_',(a1,d5.w)
        bne.s   .advance
        lea     EDIT_NAME+2(a6),a0
        move.w  d5,d1
        bsr     name_prefix_equal
        tst.l   d0
        beq.s   .exists
.advance:
        addq.l  #1,d6
        bra.s   .next
.exists:
        moveq   #ERR_FEX,d0
        bra.s   .done
.valid:
        moveq   #0,d0
.done:
        movem.l (sp)+,d5-d7/a2
        rts

;------------------------------------------------------------------------------
; action_rename / action_make_dir
; Input: A6 state with counted ACTION_PATH and, for rename, RENAME_PATH.
; Output: D0.L status. Modifies D0-D3, A0-A1 and CCR. Owns the open channel
; through CLOSE. Failed MKDR can leave its empty temporary file, so remove
; it after a successful close only when the driver explicitly rejected MKDR
; (rather than after an ambiguous transport or write error).
;------------------------------------------------------------------------------
action_rename:
        moveq   #OPEN_EXCLUSIVE,d3
        bsr.s   action_open
        bne.s   action_io_done
        lea     RENAME_PATH(a6),a1
        moveq   #IOF_RNAM,d0
        bsr.s   action_io
        bra.s   action_close

action_make_dir:
        moveq   #OPEN_NEW,d3
        bsr.s   action_open
        bne.s   action_io_done
        moveq   #IOF_MKDR,d0
        bsr.s   action_io
        move.l  d0,-(sp)
        moveq   #IOA_CLOS,d0
        trap    #2
        move.l  (sp)+,d1
        beq.s   action_io_done
        tst.l   d0
        bne.s   .restore_error
        cmpi.l  #ERR_NIMP,d1
        beq.s   .cleanup
        cmpi.l  #ERR_RDO,d1
        bne.s   .restore_error
.cleanup:
        move.l  d1,-(sp)
        lea     ACTION_PATH(a6),a0
        moveq   #IOA_DELF,d0
        trap    #2
        move.l  (sp)+,d1
.restore_error:
        move.l  d1,d0
        rts

;------------------------------------------------------------------------------
; action_open / action_io / action_close
; Input: A6 state, D3 open mode (open), D0 trap key and A0 channel (I/O),
; or D0 prior status and A0 channel (close). Output: D0.L status and CCR;
; close preserves the first error. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
action_open:
        lea     ACTION_PATH(a6),a0
        moveq   #JOB_CURRENT,d1
        moveq   #IOA_OPEN,d0
        trap    #2
action_io_done:
        tst.l   d0
        rts
action_io:
        moveq   #IO_TIMEOUT,d3
        trap    #3
        rts
action_close:
        move.l  d0,-(sp)
        moveq   #IOA_CLOS,d0
        trap    #2
        move.l  (sp)+,d1
        beq.s   action_io_done
        move.l  d1,d0
        rts
