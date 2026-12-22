;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_clipboard.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Stores counted path records in memory and LF-terminated paths on disk.
; Clipboard generations and the job-owned lock live beside cfg.
;==============================================================================

CLIP_COPY       equ     1
CLIP_CUT        equ     2
CLIP_APPLIED    equ     3                       ; omit from the next CUT generation
CLIP_RECORD_STATUS equ  PATH_SIZE               ; occupies the tail of a ROW_SIZE slot

;------------------------------------------------------------------------------
; clipboard_capture
; Input: D0.B CLIP_COPY or CLIP_CUT, A6 state. Output: replaces the shared
; clipboard or presents the write error. Modifies D0-D3, A0-A1 and CCR.
; Selection is unchanged. The staged list is freed on every return.
;------------------------------------------------------------------------------
clipboard_capture:
        movem.l d4/a2-a3,-(sp)
        move.b  d0,CLIP_MODE(a6)
        lea     CLIP_ITEMS(a6),a3
        moveq   #0,d4
.next:
        move.l  d4,d0
        bsr     directory_row_at
        move.l  a2,d0
        beq.s   .publish
        tst.l   ROW_PICK(a2)
        ble.s   .advance
        bsr     action_row_path
        lea     ACTION_PATH(a6),a0
        bsr     clipboard_validate
        tst.l   d0
        bmi.s   .release
        lea     ACTION_PATH(a6),a0
        bsr     clipboard_append
        tst.l   d0
        bne.s   .release
.advance:
        addq.l  #1,d4
        bra.s   .next
.publish:
        bsr     clipboard_lock
        tst.l   d0
        bne.s   .release
        move.l  a0,-(sp)
        bsr     clipboard_publish
        movea.l (sp)+,a0
        bsr     action_close
.release:
        move.l  d0,-(sp)
        bsr     clipboard_free
        move.l  (sp)+,d0
        bsr     transfer_batch_error
        movem.l (sp)+,d4/a2-a3
        rts

;------------------------------------------------------------------------------
; clipboard_migrate
; Input: A6 startup state with valid settings folder and empty CLIP_ITEMS.
; Output: D0.L status. Modifies D0-D3, A0-A2 and CCR. Read and validate
; legacy paths before taking the short lock. Recheck under lock so another
; window's Cut or Copy always wins. Release staged rows on every exit.
;------------------------------------------------------------------------------
clipboard_migrate:
        bsr.s   .probe
        cmpi.l  #ERR_FDNF,d0
        bne.s   .done
        lea     clipboard_legacy_main(pc),a1
        lea     clipboard_legacy_old(pc),a0
        bsr     config_legacy_open
        cmpi.l  #ERR_FDNF,d0
        beq.s   .absent
        tst.l   d0
        bne.s   .done
        bsr     clipboard_load
        tst.l   d0
        bne.s   .free
        bsr     clipboard_lock
        tst.l   d0
        bne.s   .free
        move.l  a0,-(sp)
        bsr.s   .probe
        cmpi.l  #ERR_FDNF,d0
        bne.s   .unlock
        bsr     clipboard_publish
.unlock:
        movea.l (sp)+,a0
        bsr     action_close
.free:
        move.l  d0,-(sp)
        bsr     clipboard_free
        move.l  (sp)+,d0
.done:
        rts
.absent:
        moveq   #0,d0
        rts
.probe:
        bsr     clipboard_open
        tst.l   d0
        bne.s   .done
        bra     action_close

;------------------------------------------------------------------------------
; clipboard_available
; Input: A6 state. Output: D0.L zero if the file starts with an operation
; and a valid path, nonzero otherwise. Modifies D0-D3, A0-A1 and CCR.
; A menu can race a publication, so Paste takes the lock and reads again.
;------------------------------------------------------------------------------
clipboard_available:
        movem.l d4/a5,-(sp)
        bsr     clipboard_open
        tst.l   d0
        bne.s   .done
        bsr     clipboard_header
        tst.l   d0
        bne.s   .done
        bsr     clipboard_line
        tst.l   d0
        bne.s   .close
        lea     ACTION_PATH(a6),a0
        bsr     clipboard_validate
        tst.l   d0
        bmi.s   .close
        moveq   #0,d0
.close:
        movea.l a5,a0
        bsr     action_close
.done:
        movem.l (sp)+,d4/a5
        rts

;------------------------------------------------------------------------------
; clipboard_read
; Input: A6 state with clipboard lock owned and empty CLIP_ITEMS.
; Output: D0.L status and, on success, CLIP_MODE, CLIP_TOTAL and owned path
; records. ERR_EOF denotes an empty clipboard. Invalid input is rejected
; before any filesystem change. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
clipboard_read:
        bsr     clipboard_open
        tst.l   d0
        bne.s   .done
        bsr.s   clipboard_load
        tst.l   d0
        bne.s   .done
        tst.l   CLIP_TOTAL(a6)
        bne.s   .done
        moveq   #ERR_EOF,d0
.done:
        rts

;------------------------------------------------------------------------------
; clipboard_load
; Input: owned channel A0, A6 with empty CLIP_ITEMS. Same register usage and
; results as clipboard_read, accepting a completed Cut with no paths during
; migration. Closes the channel. Caller frees any rows even on failure.
;------------------------------------------------------------------------------
clipboard_load:
        movem.l d4/a3/a5,-(sp)
        clr.l   CLIP_TOTAL(a6)
        bsr     clipboard_header
        tst.l   d0
        bne.s   .done
        move.b  d4,CLIP_MODE(a6)
        lea     CLIP_ITEMS(a6),a3
.next:
        bsr     clipboard_line
        cmpi.l  #ERR_EOF,d0
        beq.s   .end
        tst.l   d0
        bne.s   .close
        lea     ACTION_PATH(a6),a0
        bsr     clipboard_validate
        tst.l   d0
        bmi.s   .close
        lea     ACTION_PATH(a6),a0
        bsr     clipboard_append
        tst.l   d0
        bne.s   .close
        addq.l  #1,CLIP_TOTAL(a6)
        bra.s   .next
.end:
        moveq   #0,d0
.close:
        movea.l a5,a0
        bsr     action_close
.done:
        movem.l (sp)+,d4/a3/a5
        rts

;------------------------------------------------------------------------------
; clipboard_open
; Input: A6 state. Output: D0.L status and owned A0 channel on success.
; Modifies D0-D3, A0-A1 and CCR. Only recover when the primary is absent.
;------------------------------------------------------------------------------
clipboard_open:
        tst.w   CONFIG_DIRECTORY(a6)
        beq.s   .invalid
        lea     clipboard_main_name(pc),a1
        bsr     config_open_shared
        cmpi.l  #ERR_FDNF,d0
        bne.s   .done
        lea     clipboard_old_name(pc),a1
        bra     config_open_shared
.invalid:
        moveq   #ERR_INAM,d0
.done:
        rts

;------------------------------------------------------------------------------
; clipboard_header
; Input: A0 owned channel, A6 state. Output: D0.L status, owned channel
; A5 and operation D4.B on success. Closes on error. Modifies D0-D4,
; A0-A1, A5 and CCR.
;------------------------------------------------------------------------------
clipboard_header:
        movea.l a0,a5
        bsr.s   clipboard_line
        tst.l   d0
        bne.s   .close
        lea     ACTION_PATH(a6),a0
        moveq   #CLIP_CUT,d4
        cmpi.w  #3,(a0)
        bne.s   .copy
        cmpi.w  #'CU',2(a0)
        bne.s   .invalid
        cmpi.b  #'T',4(a0)
        beq.s   .done
.copy:
        moveq   #CLIP_COPY,d4
        cmpi.w  #4,(a0)
        bne.s   .invalid
        cmpi.l  #'COPY',2(a0)
        beq.s   .done
.invalid:
        moveq   #ERR_INAM,d0
.close:
        movea.l a5,a0
        bra     action_close
.done:
        rts

;------------------------------------------------------------------------------
; clipboard_line
; Input: A5 open file, A6 state. Output: counted line in ACTION_PATH,
; excluding LF and optional CR. ERR_EOF means no data. Modifies D0-D3,
; A0-A1 and CCR. The last path may end at EOF without a newline.
;------------------------------------------------------------------------------
clipboard_line:
        lea     ACTION_PATH+2(a6),a1
        movea.l a5,a0
        moveq   #PATH_MAX+1,d2
        moveq   #0,d1
        moveq   #IOB_FLIN,d0
        bsr     action_io
        tst.l   d0
        beq.s   .length
        cmpi.l  #ERR_EOF,d0
        bne.s   .done
        tst.w   d1
        beq.s   .done
.length:
        tst.w   d1
        beq.s   .invalid
        cmpi.w  #PATH_MAX+1,d1
        bhi.s   .invalid
        lea     ACTION_PATH+2(a6),a0
        cmpi.b  #10,-1(a0,d1.w)
        bne.s   .limit
        subq.w  #1,d1
        beq.s   .invalid
        cmpi.b  #13,-1(a0,d1.w)
        bne.s   .limit
        subq.w  #1,d1
.limit:
        cmpi.w  #PATH_MAX,d1
        bhi.s   .invalid
        move.w  d1,ACTION_PATH(a6)
        moveq   #0,d0
.done:
        rts
.invalid:
        moveq   #ERR_INAM,d0
        rts

;------------------------------------------------------------------------------
; clipboard_validate
; Input: A0 counted file or directory entry (without a directory suffix).
; Output: D0.L device prefix length or ERR_INAM. Preserves A0. Modifies
; D0-D3, A1 and CCR. LF cannot occur in this on-disk format. Exclude host
; separators and embedded NUL so the same bytes describe every operation.
;------------------------------------------------------------------------------
clipboard_validate:
        bsr     navigation_prefix
        tst.w   d0
        beq.s   .invalid
        move.w  (a0),d1
        sub.w   d0,d1
        ble.s   .invalid
        cmpi.w  #NAME_MAX,d1
        bhi.s   .invalid
        lea     2(a0,d0.w),a1
        subq.w  #1,d1
.next:
        move.b  (a1)+,d2
        beq.s   .invalid
        cmpi.b  #10,d2
        beq.s   .invalid
        cmpi.b  #13,d2
        beq.s   .invalid
        cmpi.b  #'/',d2
        beq.s   .invalid
        cmpi.b  #92,d2
        beq.s   .invalid
        dbra    d1,.next
        rts
.invalid:
        moveq   #ERR_INAM,d0
        rts

;------------------------------------------------------------------------------
; clipboard_append / clipboard_item / clipboard_free
; Append takes A0 counted path and A3 list pair, returns D0.L status and A1
; record on success.
; Item takes D0.L index and returns A2 record or zero. Free releases
; CLIP_ITEMS. Modifies D0-D3, A0-A2 and CCR. The two vectors accommodate
; all rows in a selection, including both full directory and file vectors.
;------------------------------------------------------------------------------
clipboard_append:
        movem.l a0/a2,-(sp)
        movea.l a3,a2
        cmpi.w  #VEC_MAX_CAP,VEC_COUNT(a2)
        bne.s   .reserve
        adda.w  #VEC_SIZE,a2
.reserve:
        bsr     directory_reserve_row
        movea.l (sp),a0
        tst.l   d0
        bne.s   .done
        clr.l   CLIP_RECORD_STATUS(a1)
        move.l  a1,-(sp)
        move.w  (a0),d0
        addq.w  #2,d0
        bsr     bytes_copy
        movea.l (sp)+,a1
        moveq   #0,d0
.done:
        movem.l (sp)+,a0/a2
        rts

clipboard_item:
        lea     CLIP_ITEMS(a6),a2
        bra     directory_list_row

clipboard_free:
        lea     CLIP_ITEMS(a6),a2
        bra     directory_free

;------------------------------------------------------------------------------
; clipboard_lock
; Input: A6 state. Output: D0.L status and owned lock channel in A0 on
; success. Modifies D0-D3, A0-A1 and CCR. All leaves fit config_locate's
; shared four-byte allowance.
;------------------------------------------------------------------------------
clipboard_lock:
        bsr     config_verify_directory
        tst.l   d0
        bne.s   .done
        lea     clipboard_lock_name(pc),a1
        bra     config_lock_named
.done:
        rts

;------------------------------------------------------------------------------
; clipboard_publish
; Input: A6 state with complete CLIP_ITEMS, CLIP_MODE and exclusive lock.
; Output: D0.L status. Modifies D0-D3, A0-A1 and CCR. Write and close the
; entire replacement before rotating the old generation. A failed publish
; leaves the primary or its backup readable by another instance.
;------------------------------------------------------------------------------
clipboard_publish:
        lea     clipboard_new_name(pc),a1
        bsr     config_delete
        tst.l   d0
        bne.s   .done
        bsr.s   clipboard_write
        tst.l   d0
        bne.s   .cleanup
        lea     clipboard_main_name(pc),a1
        lea     clipboard_old_name(pc),a0
        bsr     config_backup_file
        tst.l   d0
        bne.s   .cleanup
        lea     clipboard_new_name(pc),a1
        lea     CONFIG_PATH(a6),a0
        bsr     config_filename
        lea     clipboard_main_name(pc),a1
        bsr     config_rename
        tst.l   d0
        bne.s   .cleanup
        lea     clipboard_old_name(pc),a1
        bsr     config_delete
        moveq   #0,d0
.done:
        rts
.cleanup:
        move.l  d0,-(sp)
        lea     clipboard_new_name(pc),a1
        bsr     config_delete
        move.l  (sp)+,d0
        rts

;------------------------------------------------------------------------------
; clipboard_write
; Input: A6 state under exclusive lock. Output: D0.L status. Modifies
; D0-D3, A0-A1 and CCR. Owns the staging channel until CLOSE.
;------------------------------------------------------------------------------
clipboard_write:
        movem.l d4/a2/a5,-(sp)
        lea     clipboard_new_name(pc),a1
        lea     CONFIG_PATH(a6),a0
        bsr     config_filename
        moveq   #OPEN_NEW,d3
        bsr     config_open
        tst.l   d0
        bne.s   .done
        movea.l a0,a5
        lea     clipboard_copy_text(pc),a1
        cmpi.b  #CLIP_CUT,CLIP_MODE(a6)
        bne.s   .header
        lea     clipboard_cut_text(pc),a1
.header:
        move.w  (a1)+,d2
        bsr.s   clipboard_write_line
        tst.l   d0
        bne.s   .close
        moveq   #0,d4
.next:
        move.l  d4,d0
        bsr     clipboard_item
        move.l  a2,d0
        beq.s   .close
        cmpi.l  #CLIP_APPLIED,CLIP_RECORD_STATUS(a2)
        beq.s   .advance
        move.w  (a2),d2
        lea     2(a2),a1
        move.b  #10,(a1,d2.w)                  ; reserved byte after counted path
        addq.w  #1,d2
        bsr.s   clipboard_write_line
        tst.l   d0
        bne.s   .close
.advance:
        addq.l  #1,d4
        bra.s   .next
.close:
        movea.l a5,a0
        bsr     action_close
.done:
        movem.l (sp)+,d4/a2/a5
        rts

;------------------------------------------------------------------------------
; clipboard_write_line
; Input: A5 channel, A1 bytes, D2.W length. Output: status in D0.L.
; Modifies D0-D3, A0-A1 and CCR. A short write aborts the whole generation.
;------------------------------------------------------------------------------
clipboard_write_line:
        movea.l a5,a0
        moveq   #0,d1
        moveq   #IOB_SMUL,d0
        bsr     action_io
        tst.l   d0
        bne.s   .done
        cmp.w   d2,d1
        beq.s   .done
        moveq   #ERR_TRNS,d0
.done:
        rts

clipboard_main_name:
        dc.w    3
        dc.b    'clp'
        even
clipboard_old_name:
        dc.w    3
        dc.b    'pbk'
        even
clipboard_new_name:
        dc.w    4
        dc.b    'pnew'
clipboard_lock_name:
        dc.w    4
        dc.b    'plck'
clipboard_legacy_main:
        dc.w    24
        dc.b    'qlfilescfg_clipboard_txt'
clipboard_legacy_old:
        dc.w    19
        dc.b    'qlfilescfg_clip_old'
        even
clipboard_copy_text:
        dc.w    5
        dc.b    'COPY',10
        even
clipboard_cut_text:
        dc.w    4
        dc.b    'CUT',10
