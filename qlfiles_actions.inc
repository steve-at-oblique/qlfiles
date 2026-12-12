;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_actions.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Filesystem operations including recursive deletion. OPEN, RNAM, DELF
; and close handling follow the QLbits file commands.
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

PICK_TREE       equ     2                       ; selected nonempty folder at confirmation

;------------------------------------------------------------------------------
; action_prepare_delete / action_cancel_delete
; Input: A6 state. Output: mark selected nonempty folders and request a
; single recursive warning, or restore ordinary selection on cancel.
; Modifies D0-D3, A0-A1 and CCR. An unreadable or empty folder never grants
; permission to descend, even when another selected folder is nonempty.
;------------------------------------------------------------------------------
action_prepare_delete:
        ; Preserve the attempted path displayed for a previous navigation
        ; failure. The inspection scans use NEXT_PATH for each folder.
        lea     -PATH_SIZE(sp),sp
        lea     NEXT_PATH(a6),a0
        movea.l sp,a1
        bsr     transfer_copy_path
        moveq   #1,d0
        bsr.s   action_mark_folders
        movea.l sp,a0
        lea     NEXT_PATH(a6),a1
        bsr     transfer_copy_path
        lea     PATH_SIZE(sp),sp
        rts

action_cancel_delete:
        moveq   #0,d0
; D0.B selects inspection (nonzero) or reset. Same contract as above.
action_mark_folders:
        movem.l d4-d5/a2,-(sp)
        move.b  d0,d5
        clr.b   DELETE_TREE(a6)
        moveq   #0,d4
.next:
        cmp.w   CURRENT_LIST+LIST_DIRS+VEC_COUNT(a6),d4
        bhs.s   .done
        move.l  d4,d0
        bsr     directory_row_at
        addq.l  #1,d4
        tst.l   ROW_PICK(a2)
        ble.s   .next
        move.l  #1,ROW_PICK(a2)
        tst.b   d5
        beq.s   .next
        bsr     action_delete_path
        tst.l   d0
        bne.s   .next
        lea     ACTION_PATH(a6),a0
        bsr     action_check_empty
        cmpi.l  #DELETE_NOT_EMPTY,d0
        bne.s   .next
        move.l  #PICK_TREE,ROW_PICK(a2)
        st      DELETE_TREE(a6)
        bra.s   .next
.done:
        movem.l (sp)+,d4-d5/a2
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
        clr.b   DELETE_TREE(a6)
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
        bsr     app_reload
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
; action_delete_path
; Input: A2 selected row, A6 state. Output: D0.L status and validated
; ACTION_PATH. Modifies D0-D3, A0-A1 and CCR. Reject traversal names and
; protect the settings tree when removing a folder or its ancestors.
;------------------------------------------------------------------------------
action_delete_path:
        lea     CURRENT_PATH(a6),a0
        lea     ACTION_PATH(a6),a1
        bsr     transfer_join_row
        tst.l   d0
        bne.s   .done
        cmpi.b  #TYPE_DIR,ROW_TYPE(a2)
        bne.s   .done
        tst.w   CONFIG_DIRECTORY(a6)
        beq.s   .done
        lea     ACTION_PATH(a6),a0
        bra     transfer_protect_path
.done:
        rts

;------------------------------------------------------------------------------
; action_delete_row
; Input: A2 confirmed row, A6 state. Output: D0.L first deletion failure
; or zero. Modifies D0-D3, A0-A1 and CCR. Only roots marked before the
; dialog can authorize deleting children.
;------------------------------------------------------------------------------
action_delete_row:
        bsr.s   action_delete_path
        tst.l   d0
        bne.s   .done
        move.l  a3,-(sp)
        lea     ACTION_PATH(a6),a3
        cmpi.b  #TYPE_DIR,ROW_TYPE(a2)
        bne.s   .node
        cmpi.l  #PICK_TREE,ROW_PICK(a2)
        beq.s   .node
        bsr     action_remove_empty
        bra.s   .restore
.node:
        bsr.s   action_delete_node
.restore:
        movea.l (sp)+,a3
.done:
        rts

;------------------------------------------------------------------------------
; action_delete_node
; Input: A3 writable counted item path without added separator, A2 row,
; A6 state. Output: D0.L status. Modifies D0-D3, A0-A1 and CCR. Recheck
; files before DELF so a missing item or replacement folder is never
; treated as a confirmed file.
;------------------------------------------------------------------------------
action_delete_node:
        movea.l a3,a0
        cmpi.b  #TYPE_DIR,ROW_TYPE(a2)
        beq.s   action_delete_folder
        lea     DIR_BUFFER(a6),a1
        moveq   #HDR_NAME,d2
        bsr     directory_read_header
        tst.l   d0
        bne.s   .done
        cmpi.w  #HDR_TYPE+1,d1
        blo.s   .missing
        cmpi.b  #TYPE_DIR,DIR_BUFFER+HDR_TYPE(a6)
        beq.s   .missing
        bra     action_remove_item
.done:
        rts
.missing:
        moveq   #ERR_FDNF,d0
        rts

;------------------------------------------------------------------------------
; action_delete_folder
; Input: A0 and A3 point to the same writable folder path, A6 state.
; Output: D0.L first child or folder error, zero on success. Modifies
; D0-D3, A0-A1 and CCR. Each level owns one snapshot and one child path.
; Each descent consumes at least two of the 36 name bytes. Unwind all
; snapshots on failure and leave the affected ancestors in place.
;------------------------------------------------------------------------------
action_delete_folder:
        bsr     transfer_scan_folder
        tst.l   d0
        bne.s   .done
        movem.l d4/a2-a4,-(sp)
        lea     -LIST_SIZE-PATH_SIZE(sp),sp
        movea.l sp,a4
        lea     NEXT_LIST(a6),a0
        movea.l a4,a1
        bsr     app_move_list
        movea.l a3,a0
        bsr     transfer_add_separator
        moveq   #0,d4
.next:
        movea.l a4,a2
        move.l  d4,d0
        bsr     directory_list_row
        move.l  a2,d0
        beq.s   .release
        movea.l a3,a0
        lea     LIST_SIZE(a4),a1
        bsr     transfer_join_row
        tst.l   d0
        bne.s   .release
        move.l  a3,-(sp)
        lea     LIST_SIZE(a4),a3
        bsr.s   action_delete_node
        movea.l (sp)+,a3
        tst.l   d0
        bne.s   .release
        addq.l  #1,d4
        bra.s   .next
.release:
        subq.w  #1,(a3)
        move.l  d0,-(sp)
        movea.l a4,a2
        bsr     directory_free
        move.l  (sp)+,d0
        lea     LIST_SIZE+PATH_SIZE(sp),sp
        movem.l (sp)+,d4/a2-a4
        tst.l   d0
        beq.s   action_remove_empty
.done:
        rts

;------------------------------------------------------------------------------
; action_remove_empty / action_remove_item
; Input: A3 counted item, A6 state. Output: D0.L deletion status. Modifies
; D0-D3, A0-A1 and CCR. Both Delete and Cut recheck folders immediately
; before removal to catch entries added after the snapshot.
;------------------------------------------------------------------------------
action_remove_empty:
        movea.l a3,a0
        bsr.s   action_check_empty
        tst.l   d0
        beq.s   action_remove_item
        rts
action_remove_item:
        movea.l a3,a0
        moveq   #IOA_DELF,d0
        trap    #2
        rts

;------------------------------------------------------------------------------
; action_check_empty
; Input: A0 counted folder, A6 state, NEXT_LIST empty. Output: D0.L zero,
; DELETE_NOT_EMPTY or scan error. Modifies D0-D3, A0-A1 and CCR. Release
; the temporary listing before returning to the caller.
;------------------------------------------------------------------------------
action_check_empty:
        bsr     transfer_scan_folder
        tst.l   d0
        bne.s   .done
        move.l  a2,-(sp)
        lea     NEXT_LIST(a6),a2
        move.w  LIST_DIRS+VEC_COUNT(a2),d0
        or.w    LIST_FILES+VEC_COUNT(a2),d0
        move.w  d0,-(sp)
        bsr     directory_free
        moveq   #0,d0
        tst.w   (sp)+
        beq.s   .restore
        move.l  #DELETE_NOT_EMPTY,d0
.restore:
        movea.l (sp)+,a2
.done:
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
