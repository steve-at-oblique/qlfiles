;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_transfer.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Executes clipboard batches and traverses native directories. Each copied
; CUT tree owns a postorder list of source paths until its copy is complete.
;==============================================================================

TF_SOURCE       equ     0
TF_DEST         equ     TF_SOURCE+PATH_SIZE
TF_LIST         equ     TF_DEST+PATH_SIZE       ; owned source listing while descending
; A regular file never owns a child list. Use those same 16 bytes for
; two ROW_BYTES/ROW_DATE pairs so recursion needs no additional stack.
TF_FROM_INFO    equ     TF_LIST
TF_TO_INFO      equ     TF_FROM_INFO+8
TF_PARENT       equ     TF_LIST+LIST_SIZE       ; destination directory length
TF_TYPE         equ     TF_PARENT+2
TF_SIZE         equ     TF_TYPE+2

LOOK_INSIDE     equ     0                     ; leaf would enter an existing directory
LOOK_ADOPT      equ     1                     ; MAKE_DIR would absorb existing items

;------------------------------------------------------------------------------
; transfer_paste
; Input: A0 counted physical destination directory, A6 state. Output:
; refreshed current listing if open, plus any batch report. Modifies
; D0-D3, A0-A1 and CCR. The exclusive lock covers reading, processing
; and publishing CUT results.
;------------------------------------------------------------------------------
transfer_paste:
        movem.l d4-d7/a2-a5,-(sp)
        clr.l   TRANSFER_DONE(a6)
        clr.l   TRANSFER_FAILED(a6)
        clr.l   TRANSFER_OMIT(a6)
        clr.l   TRANSFER_ERROR(a6)
        clr.l   TRANSFER_INDEX(a6)
        clr.w   TRANSFER_POLICY(a6)
        clr.b   TRANSFER_STOP(a6)
        lea     TRANSFER_TARGET(a6),a1
        bsr     transfer_copy_path
        bsr     clipboard_lock
        tst.l   d0
        bne     .batch_error
        movea.l a0,a5
        bsr     clipboard_read
        tst.l   d0
        bne     .unlock
        lea     TRANSFER_TARGET(a6),a0
        bsr     transfer_check_directory
        tst.l   d0
        bne     .unlock
        bsr     transfer_allocate
        tst.l   d0
        bne     .unlock
        moveq   #0,d4
        move.b  #STATUS_TRANSFER,STATUS_KIND(a6)
        bsr     window_draw
.next:
        move.l  d4,d0
        bsr     clipboard_item
        move.l  a2,d0
        beq.s   .finish
        movea.l a2,a4
        addq.l  #1,TRANSFER_INDEX(a6)
        clr.l   TRANSFER_BYTES(a6)
        clr.w   TRANSFER_LIMIT_PATH(a6)
        bsr     window_progress
        movea.l a4,a0
        bsr     transfer_one
        tst.l   d0
        beq.s   .success
        cmpi.l  #TRANSFER_CANCEL,d0
        beq.s   .canceled
        cmpi.l  #TRANSFER_SKIPPED,d0
        beq.s   .skipped
        cmpi.l  #TRANSFER_PATH_LIMIT,d0
        bne.s   .failed
        bsr.s   transfer_keep_limit
.failed:
        addq.l  #1,TRANSFER_FAILED(a6)
        bra.s   .save
.success:
        addq.l  #1,TRANSFER_DONE(a6)
        moveq   #CLIP_APPLIED,d0
        bra.s   .save
.skipped:
        addq.l  #1,TRANSFER_OMIT(a6)
.save:
        move.l  d0,CLIP_RECORD_STATUS(a4)
        addq.l  #1,d4
        bra.s   .next
.canceled:
        st      TRANSFER_STOP(a6)
.finish:
        bsr     transfer_release
        moveq   #0,d0
        cmpi.b  #CLIP_CUT,CLIP_MODE(a6)
        bne.s   .refresh
        tst.l   TRANSFER_DONE(a6)
        beq.s   .refresh
        bsr     clipboard_publish
.refresh:
        move.l  d0,-(sp)
        clr.b   STATUS_KIND(a6)
        tst.w   CURRENT_PATH(a6)
        beq.s   .refreshed
        st      LIST_STALE(a6)
        bsr     app_reload
.refreshed:
        move.l  (sp)+,d0
.unlock:
        movea.l a5,a0
        bsr     action_close
.batch_error:
        move.l  d0,TRANSFER_ERROR(a6)
        bsr     transfer_report
        movem.l (sp)+,d4-d7/a2-a5
        rts

;------------------------------------------------------------------------------
; transfer_keep_limit
; Input: D4.L clipboard index, A6 state with its first overlong child
; recorded, if any. Output: D0.L TRANSFER_PATH_LIMIT. Modifies D0-D3,
; A0-A1, A3 and CCR. The report owns this optional detail until dismissal.
; If storage is unavailable, the report still has the original path.
;------------------------------------------------------------------------------
transfer_keep_limit:
        tst.w   TRANSFER_LIMIT_PATH(a6)
        beq.s   .done
        lea     TRANSFER_LIMIT_PATH(a6),a0
        lea     TRANSFER_LIMIT_REPORTS(a6),a3
        bsr     clipboard_append
        tst.l   d0
        bne.s   .done
        move.l  d4,CLIP_RECORD_STATUS(a1)
.done:
        move.l  #TRANSFER_PATH_LIMIT,d0
        rts

;------------------------------------------------------------------------------
; transfer_one
; Input: A0 counted clipboard reference, A6 state under the lock.
; Output: D0.L status. Modifies D0-D3, A0-A1 and CCR. Try an exclusive
; native rename for a same-drive CUT without a collision. For a fallback
; move, source deletion starts only after the entire tree has copied.
;------------------------------------------------------------------------------
transfer_one:
        movem.l d4-d7/a2-a5,-(sp)
        lea     -TF_SIZE(sp),sp
        movea.l sp,a4
        lea     TF_SOURCE(a4),a1
        bsr     transfer_copy_path
        lea     TF_SOURCE(a4),a3
        bsr     transfer_find_source
        tst.l   d0
        bne     .done
        move.b  d1,TRANSFER_TYPE_TOP(a6)        ; nested conflicts still belong to a folder
        bsr     transfer_source_info
        lea     TRANSFER_TARGET(a6),a0
        move.w  (a0),TF_PARENT(a4)
        lea     TF_DEST(a4),a1
        bsr     transfer_join_row
        tst.l   d0
        bne.s   .done
        lea     TF_SOURCE(a4),a0
        lea     TF_DEST(a4),a1
        bsr     counted_name_equal
        tst.l   d0
        beq.s   .same
        cmpi.b  #TYPE_DIR,TF_TYPE(a4)
        bne.s   .protect
        lea     TRANSFER_TARGET(a6),a0
        lea     TF_SOURCE(a4),a1
        bsr     transfer_under
        tst.l   d0
        beq.s   .inside
.protect:
        lea     TF_DEST(a4),a0
        bsr     transfer_protect_path
        tst.l   d0
        bne.s   .done
        cmpi.b  #CLIP_CUT,CLIP_MODE(a6)
        bne.s   .copy
        lea     TF_SOURCE(a4),a0
        bsr     transfer_protect_path
        tst.l   d0
        bne.s   .done
        bsr.s   transfer_try_rename
        tst.l   d0
        beq.s   .done
        cmpi.l  #ERR_NIMP,d0
        bne.s   .done
.copy:
        bsr     transfer_copy_node
        tst.l   d0
        bne.s   .release
        cmpi.b  #CLIP_CUT,CLIP_MODE(a6)
        bne.s   .release
        bsr     transfer_delete_copied
.release:
        move.l  d0,-(sp)
        lea     TRANSFER_REMOVE(a6),a2
        bsr     directory_free
        move.l  (sp)+,d0
.done:
        lea     TF_SIZE(sp),sp
        movem.l (sp)+,d4-d7/a2-a5
        rts
.same:
        move.l  #TRANSFER_SAME,d0
        bra.s   .done
.inside:
        move.l  #TRANSFER_INSIDE,d0
        bra.s   .done

;------------------------------------------------------------------------------
; transfer_source_info
; Input: A2 source directory row, A4 transfer frame. Output: type and
; metadata retained across destination scans. Modifies CCR only. For
; directories app_move_list replaces the metadata before descending.
;------------------------------------------------------------------------------
transfer_source_info:
        move.b  ROW_TYPE(a2),TF_TYPE(a4)
        move.l  ROW_BYTES(a2),TF_FROM_INFO+ROW_BYTES(a4)
        move.l  ROW_DATE(a2),TF_FROM_INFO+ROW_DATE(a4)
        rts

;------------------------------------------------------------------------------
; transfer_try_rename
; Input: A4 validated source and destination frame, A6 state. Output:
; D0.L zero if moved, ERR_NIMP to request copy fallback, or an error.
; Modifies D0-D3, A0-A1 and CCR. Restrict RNAM to the same drive because
; some drivers ignore the destination unit when renaming.
;------------------------------------------------------------------------------
transfer_try_rename:
        movem.l d4/a2,-(sp)
        lea     TF_SOURCE(a4),a0
        bsr     navigation_prefix
        move.w  d0,d4
        lea     TF_DEST(a4),a0
        bsr     navigation_prefix
        cmp.w   d4,d0
        bne.s   .fallback
        lea     TF_SOURCE+2(a4),a1
        addq.l  #2,a0
        move.w  d4,d1
        bsr     name_prefix_equal
        tst.l   d0
        bne.s   .fallback
        bsr     transfer_destination
        tst.l   d0
        bne.s   .done
        move.l  a2,d0
        bne.s   .fallback
        lea     TF_SOURCE(a4),a0
        moveq   #OPEN_EXCLUSIVE,d3
        bsr     config_open
        tst.l   d0
        bne.s   .rejected
        lea     TF_DEST(a4),a1
        moveq   #IOF_RNAM,d0
        bsr     action_io
        move.l  d0,d4
        bsr     action_close
        tst.l   d4
        beq.s   .done
        move.l  d4,d0
.rejected:
        cmpi.l  #ERR_NIMP,d0
        beq.s   .fallback
        cmpi.l  #ERR_BPAR,d0
        beq.s   .fallback
        cmpi.l  #ERR_RDO,d0
        beq.s   .fallback
        cmpi.l  #ERR_FEX,d0                    ; destination appeared after the scan
        beq.s   .fallback
        cmpi.b  #TYPE_DIR,TF_TYPE(a4)
        bne.s   .done
        cmpi.l  #ERR_FDIU,d0                   ; some drivers open directories shared
        beq.s   .fallback
.done:
        movem.l (sp)+,d4/a2
        rts
.fallback:
        moveq   #ERR_NIMP,d0
        bra.s   .done

;------------------------------------------------------------------------------
; transfer_copy_node
; Input: A4 frame with source, destination, destination parent length and
; type. Output: D0.L status or skip/cancel. Modifies D0-D3, A0-A1 and CCR.
; For CUT, queue the copied path only after all of its children succeed.
;------------------------------------------------------------------------------
transfer_copy_node:
        movem.l d4/a2-a3,-(sp)
        bsr     transfer_destination
        tst.l   d0
        bne.s   .done
        move.l  a2,d4
        beq.s   .new
        move.b  ROW_TYPE(a2),d0
        cmpi.b  #TYPE_DIR,TF_TYPE(a4)
        beq.s   .folder_exists
        cmpi.b  #TYPE_DIR,d0
        beq.s   .wrong_type
        bsr     transfer_choose_collision
        tst.l   d0
        bne.s   .done
        bra.s   .file
.folder_exists:
        cmpi.b  #TYPE_DIR,d0
        bne.s   .wrong_type
.new:
        cmpi.b  #TYPE_DIR,TF_TYPE(a4)
        beq.s   .folder
.file:
        bsr     transfer_copy_file
        bra.s   .queue
.folder:
        bsr.s   transfer_copy_folder
.queue:
        tst.l   d0
        bne.s   .done
        cmpi.b  #CLIP_CUT,CLIP_MODE(a6)
        bne.s   .done
        lea     TF_SOURCE(a4),a0
        lea     TRANSFER_REMOVE(a6),a3
        bsr     clipboard_append
        tst.l   d0
        bne.s   .done
        move.b  TF_TYPE(a4),CLIP_RECORD_STATUS(a1)
.done:
        movem.l (sp)+,d4/a2-a3
        rts
.wrong_type:
        move.l  #TRANSFER_TYPE,d0
        bra.s   .done

;------------------------------------------------------------------------------
; transfer_copy_folder
; Input: A4 directory frame, D4.L zero if destination is absent. Output:
; D0.L status or skip/cancel. Modifies D0-D3, A0-A1 and CCR. Snapshot
; immediate children before creating anything, then visit them depth-first.
; A failed or skipped child prevents deletion of the entire source tree.
;------------------------------------------------------------------------------
transfer_copy_folder:
        movem.l d4-d7/a2-a5,-(sp)
        moveq   #0,d7
        lea     TF_SOURCE(a4),a0
        bsr     transfer_scan_folder
        tst.l   d0
        bne     .done
        lea     NEXT_LIST(a6),a0
        lea     TF_LIST(a4),a1
        bsr     app_move_list
        tst.l   d4
        bne.s   .children
        lea     TF_DEST(a4),a0
        lea     ACTION_PATH(a6),a1
        bsr     transfer_copy_path
        bsr     action_make_dir
        tst.l   d0
        bne     .release
.children:
        lea     TF_DEST(a4),a0
        bsr     transfer_add_separator
        lea     TF_SOURCE(a4),a0
        bsr     transfer_add_separator
        movea.l a4,a5
        lea     -TF_SIZE(sp),sp
        movea.l sp,a4
        moveq   #0,d6
.next:
        lea     TF_LIST(a5),a2
        move.l  d6,d0
        bsr     directory_list_row
        move.l  a2,d0
        beq.s   .children_done
        bsr     transfer_source_info
        lea     TF_SOURCE(a5),a0
        lea     TF_SOURCE(a4),a1
        bsr     transfer_join_row
        tst.l   d0
        bne.s   .source_error
        lea     TF_DEST(a5),a0
        move.w  (a0),TF_PARENT(a4)
        lea     TF_DEST(a4),a1
        bsr     transfer_join_row
        tst.l   d0
        bne.s   .destination_error
        bsr     transfer_copy_node
        bra.s   .child_result
.source_error:
        cmpi.l  #TRANSFER_PATH_LIMIT,d0
        bne.s   .child_result
        moveq   #ERR_INAM,d0
        bra.s   .child_result
.destination_error:
        cmpi.l  #TRANSFER_PATH_LIMIT,d0
        bne.s   .child_result
        tst.w   TRANSFER_LIMIT_PATH(a6)
        bne.s   .child_result
        lea     TF_SOURCE(a4),a0
        lea     TRANSFER_LIMIT_PATH(a6),a1
        bsr     transfer_copy_path
        move.l  #TRANSFER_PATH_LIMIT,d0
.child_result:
        cmpi.l  #TRANSFER_CANCEL,d0
        beq.s   .cancel
        tst.l   d0
        beq.s   .advance
        tst.l   d7
        bmi.s   .advance
        move.l  d0,d7
.advance:
        addq.l  #1,d6
        bra.s   .next
.cancel:
        move.l  d0,d7
.children_done:
        lea     TF_SIZE(sp),sp
        movea.l a5,a4
        subq.w  #1,TF_SOURCE(a4)
        subq.w  #1,TF_DEST(a4)
        move.l  d7,d0
.release:
        move.l  d0,-(sp)
        lea     TF_LIST(a4),a2
        bsr     directory_free
        move.l  (sp)+,d0
.done:
        movem.l (sp)+,d4-d7/a2-a5
        rts

;------------------------------------------------------------------------------
; transfer_delete_copied
; Input: A6 state with all paths copied successfully, in postorder.
; Output: D0.L first deletion error. Modifies D0-D3, A0-A1 and CCR. Scan
; directories again to guard entries newly added by another job.
;------------------------------------------------------------------------------
transfer_delete_copied:
        movem.l d4/a2-a3,-(sp)
        moveq   #0,d4
.next:
        move.l  d4,d0
        lea     TRANSFER_REMOVE(a6),a2
        bsr     directory_list_row
        move.l  a2,d0
        beq.s   .done
        movea.l a2,a3
        cmpi.b  #TYPE_DIR,CLIP_RECORD_STATUS(a3)
        bne.s   .delete
        bsr     action_remove_empty
        bra.s   .result
.delete:
        bsr     action_remove_item
.result:
        tst.l   d0
        bne.s   .done
        addq.l  #1,d4
        bra.s   .next
.done:
        movem.l (sp)+,d4/a2-a3
        rts

;------------------------------------------------------------------------------
; transfer_find_source
; Input: A3 counted source path, A6 state. Output: D0.L status, D1.B type,
; A2 scratch row valid until DIR_BUFFER is next used. Modifies D0-D3,
; A0-A2 and CCR. Walk actual directory boundaries so literal underscores
; in a leaf stay in its destination name. Exact matches take precedence.
;------------------------------------------------------------------------------
transfer_find_source:
        movem.l d4-d7,-(sp)
        movea.l a3,a0
        bsr     clipboard_validate
        tst.l   d0
        bmi.s   .done
        move.w  d0,d5
.next:
        movea.l a3,a0
        bsr     transfer_scan_prefix
        tst.l   d0
        bne.s   .done
        bsr.s   transfer_lookup
        move.l  a2,d7
        beq.s   .descend
        lea     DIR_BUFFER(a6),a1
        movea.l a2,a0
        moveq   #ROW_SIZE,d0
        bsr     bytes_copy
.descend:
        lea     NEXT_LIST(a6),a2
        bsr     directory_free
        tst.l   d7
        bne.s   .found
        cmp.w   d5,d4
        beq.s   .missing
        move.w  d4,d5
        bra.s   .next
.found:
        lea     DIR_BUFFER(a6),a2
        move.b  ROW_TYPE(a2),d1
        moveq   #0,d0
.done:
        movem.l (sp)+,d4-d7
        rts
.missing:
        moveq   #ERR_FDNF,d0
        bra.s   .done

;------------------------------------------------------------------------------
; transfer_lookup
; Input: A3 counted item, D5.W directory prefix length, and NEXT_LIST.
; Output: A2 exact row or zero, D4.W deepest matching folder prefix,
; D6.B LOOK_* flags. Modifies D0-D4, D6, A0-A2 and CCR. Detect both
; native underscore redirection and adoption by MAKE_DIR.
;------------------------------------------------------------------------------
transfer_lookup:
        movem.l d7/a4-a5,-(sp)
        move.w  d5,d4
        moveq   #0,d6
        moveq   #0,d7
        suba.l  a5,a5
        lea     2(a3,d5.w),a4
.next:
        move.l  d7,d0
        lea     NEXT_LIST(a6),a2
        bsr     directory_list_row
        move.l  a2,d0
        beq.s   .done
        move.w  (a3),d1
        sub.w   d5,d1
        moveq   #0,d0
        move.b  ROW_NAME_LEN(a2),d0
        cmp.w   d0,d1
        bls.s   .compare
        move.w  d0,d1
.compare:
        movea.l a4,a0
        lea     ROW_NAME(a2),a1
        bsr     name_prefix_equal
        tst.l   d0
        bne.s   .advance
        moveq   #0,d0
        move.b  ROW_NAME_LEN(a2),d0
        add.w   d5,d0
        cmp.w   (a3),d0
        beq.s   .exact
        bhi.s   .adopt
        cmpi.b  #TYPE_DIR,ROW_TYPE(a2)
        bne.s   .advance
        cmpi.b  #'_',(a0)
        bne.s   .advance
        bset    #LOOK_INSIDE,d6
        addq.w  #1,d0
        cmp.w   (a3),d0
        bhs.s   .advance
        cmp.w   d4,d0
        bls.s   .advance
        move.w  d0,d4
        bra.s   .advance
.adopt:
        cmpi.b  #'_',(a1)
        bne.s   .advance
        bset    #LOOK_ADOPT,d6
        bra.s   .advance
.exact:
        movea.l a2,a5
.advance:
        addq.l  #1,d7
        bra.s   .next
.done:
        movea.l a5,a2
        movem.l (sp)+,d7/a4-a5
        rts

;------------------------------------------------------------------------------
; transfer_destination
; Input: A4 frame with destination and parent length. Output: D0.L
; status, A2 zero if absent or a scratch row with the existing type.
; Saves size and date in TF_TO_INFO before releasing the scanned rows.
; Modifies D0-D3, A0-A2 and CCR. An absent name must not redirect into a
; different folder or cause MAKE_DIR to absorb other entries.
;------------------------------------------------------------------------------
transfer_destination:
        movem.l d4-d7/a3,-(sp)
        lea     TF_DEST(a4),a3
        movea.l a3,a0
        move.w  TF_PARENT(a4),d5
        bsr.s   transfer_scan_prefix
        tst.l   d0
        bne.s   .done
        bsr     transfer_lookup
        move.l  a2,d7
        beq.s   .free
        move.b  ROW_TYPE(a2),DIR_BUFFER+ROW_TYPE(a6)
        move.l  ROW_BYTES(a2),TF_TO_INFO+ROW_BYTES(a4)
        move.l  ROW_DATE(a2),TF_TO_INFO+ROW_DATE(a4)
.free:
        lea     NEXT_LIST(a6),a2
        bsr     directory_free
        suba.l  a2,a2
        moveq   #0,d0
        tst.l   d7
        bne.s   .exact
        btst    #LOOK_INSIDE,d6
        bne.s   .conflict
        cmpi.b  #TYPE_DIR,TF_TYPE(a4)
        bne.s   .done
        btst    #LOOK_ADOPT,d6
        beq.s   .done
.conflict:
        moveq   #ERR_FEX,d0
        bra.s   .done
.exact:
        lea     DIR_BUFFER(a6),a2
.done:
        movem.l (sp)+,d4-d7/a3
        rts

;------------------------------------------------------------------------------
; transfer_scan_folder / transfer_scan_prefix
; Input: A0 directory item without its separator for Folder, or A0
; counted path and D5.W prefix length including separator for Prefix.
; Output: D0.L status, NEXT_LIST owns resulting rows on success. Modifies
; D0-D3, A0-A1 and CCR. NEXT_LIST must be empty on entry.
;------------------------------------------------------------------------------
transfer_scan_folder:
        lea     NEXT_PATH(a6),a1
        bsr     transfer_copy_path
        lea     NEXT_PATH(a6),a0
        bsr.s   transfer_add_separator
        bra.s   transfer_scan_next

transfer_scan_prefix:
        lea     NEXT_PATH(a6),a1
        move.w  d5,(a1)+
        addq.l  #2,a0
        move.w  d5,d0
        bsr     bytes_copy

transfer_scan_next:
        lea     NEXT_PATH(a6),a0
        bsr     navigation_prefix
        move.b  d0,NEXT_ROOT(a6)
        move.b  #SCAN_TRANSFER,DIRECTORY_MODE(a6)
        bsr     directory_scan
        clr.b   DIRECTORY_MODE(a6)
        rts

;------------------------------------------------------------------------------
; transfer_check_directory / transfer_add_separator
; Input: A0 counted path, A6 state. Check returns D0.L directory status
; for a normalized prefix. Add appends '_' in place to a path with room.
; Modifies D0-D3, A0-A1 and CCR (Add only D0 and CCR).
;------------------------------------------------------------------------------
transfer_check_directory:
        bsr     navigation_prefix
        tst.w   d0
        beq.s   .invalid
        move.w  (a0),d1
        sub.w   d0,d1
        cmpi.w  #NAME_MAX+1,d1
        bhi.s   .invalid
        move.w  (a0),d1
        cmpi.b  #'_',1(a0,d1.w)
        bne.s   .invalid
        bra     directory_check_path
.invalid:
        moveq   #ERR_INAM,d0
        rts

transfer_add_separator:
        move.w  (a0),d0
        move.b  #'_',2(a0,d0.w)
        addq.w  #1,(a0)
        rts

;------------------------------------------------------------------------------
; transfer_copy_path / transfer_join_row
; Input: A0 counted path or parent, A1 destination, A2 leaf row for Join.
; Output: copied path or D0.L join status. Modifies D0-D3, A0-A1 and CCR.
; Join returns TRANSFER_PATH_LIMIT when the body exceeds 36 bytes.
;------------------------------------------------------------------------------
transfer_copy_path:
        move.w  (a0),d0
        addq.w  #2,d0
        bra     bytes_copy

transfer_join_row:
        bsr     navigation_prefix
        tst.w   d0
        beq.s   .invalid
        move.w  (a0)+,d1
        moveq   #0,d2
        move.b  ROW_NAME_LEN(a2),d2
        beq.s   .invalid
        cmpi.b  #'.',ROW_NAME(a2)
        bne.s   .length
        cmpi.w  #1,d2
        beq.s   .invalid
        cmpi.w  #2,d2
        bne.s   .length
        cmpi.b  #'.',ROW_NAME+1(a2)
        beq.s   .invalid
.length:
        move.w  d1,d3
        add.w   d2,d3
        sub.w   d0,d3
        cmpi.w  #NAME_MAX,d3
        bhi.s   .too_long
        move.l  a1,-(sp)
        add.w   d0,d3
        move.w  d3,(a1)+
        move.w  d1,d0
        bsr     bytes_copy
        lea     ROW_NAME(a2),a0
        move.w  d2,d0
        bsr     bytes_copy
        movea.l (sp)+,a0
        bsr     clipboard_validate
        tst.l   d0
        bmi.s   .done
        moveq   #0,d0
.done:
        rts
.invalid:
        moveq   #ERR_INAM,d0
        rts
.too_long:
        move.l  #TRANSFER_PATH_LIMIT,d0
        rts

;------------------------------------------------------------------------------
; transfer_under
; Input: A0 candidate, A1 possible ancestor without an added separator.
; Output: D0.L zero for equal paths or a descendant on an underscore
; boundary, 1 otherwise. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
transfer_under:
        move.w  (a1)+,d1
        beq.s   .outside
        move.w  (a0)+,d2
        cmp.w   d1,d2
        blo.s   .outside
        beq.s   .prefix
        cmpi.b  #'_',(a0,d1.w)
        bne.s   .outside
.prefix:
        bra     name_prefix_equal
.outside:
        moveq   #1,d0
        rts

;------------------------------------------------------------------------------
; transfer_protect_path
; Input: A0 counted source or destination item, A6 state. Output: D0.L
; status. Modifies D0-D3, A0-A1 and CCR. Protect the lock's directory,
; its ancestors and its contents from concurrent clipboard mutations.
;------------------------------------------------------------------------------
transfer_protect_path:
        move.l  a0,-(sp)
        lea     CONFIG_DIRECTORY(a6),a1
        subq.w  #1,(a1)
        bsr.s   transfer_under
        addq.w  #1,CONFIG_DIRECTORY(a6)
        movea.l (sp)+,a1
        tst.l   d0
        beq.s   .protected
        lea     CONFIG_DIRECTORY(a6),a0
        bsr.s   transfer_under
        tst.l   d0
        beq.s   .protected
        moveq   #0,d0
        rts
.protected:
        move.l  #TRANSFER_PROTECTED,d0
        rts
