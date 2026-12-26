;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_directory.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Reads directory streams and owns the staging arrays until a scan succeeds.
; Record handling and file-size recovery are adapted from QL Studio and QLbits.
;==============================================================================

SIZE_UNKNOWN    equ     -1                      ; impossible after header subtraction

;------------------------------------------------------------------------------
; directory_scan
; Input: A6 state with proposed counted path and root length. Output: D0.L
; QDOS status. On success NEXT_LIST owns the arrays (unless DIRECTORY_MODE
; requests an inspection only). SCAN_TRANSFER lists rows without fetching
; sizes. Normal scans cache free/total sectors after a successful close
; and return the largest known file size in D1.L. On
; failure NEXT_LIST is empty. Modifies D0-D3, A0-A1 and CCR.
; Owns its channel until it closes.
;------------------------------------------------------------------------------
directory_scan:
        movem.l d4-d7/a2-a5,-(sp)
        tst.b   DIRECTORY_MODE(a6)
        beq.s   .verify
        cmpi.b  #SCAN_TRANSFER,DIRECTORY_MODE(a6)
        bne.s   .open                          ; the parent was already verified
.verify:
        lea     NEXT_PATH(a6),a0
        moveq   #0,d0
        move.b  NEXT_ROOT(a6),d0
        bsr     directory_check_path
        tst.l   d0
        bne     .finish
.open:
        lea     NEXT_PATH(a6),a0
        moveq   #OPEN_DIR,d3
        moveq   #JOB_CURRENT,d1
        moveq   #IOA_OPEN,d0
        trap    #2
        tst.l   d0
        bne     .finish
        movea.l a0,a5
        moveq   #0,d7                           ; bytes carried from a short read
.read:
        lea     DIR_BUFFER(a6),a1
        adda.w  d7,a1
        move.w  #DIR_BUFFER_SIZE,d2
        sub.w   d7,d2
        movea.l a5,a0
        moveq   #0,d1
        moveq   #IO_TIMEOUT,d3
        moveq   #IOB_FMUL,d0
        trap    #3
        move.l  d0,d4
        beq.s   .read_count
        cmpi.l  #ERR_EOF,d4
        beq.s   .read_count
        cmpi.l  #ERR_NC,d4
        bne.s   .close
        tst.w   d1
        beq.s   .close                         ; no progress this timeout
.read_count:
        cmp.w   d2,d1
        bhi.s   .bad_stream
        tst.w   d1
        bne.s   .available
        tst.l   d4
        beq.s   .bad_stream                    ; a successful read must make progress
.available:
        add.w   d1,d7
        move.w  d7,d5
        andi.w  #0-HDR_SIZE,d5
        sub.w   d5,d7
        lea     DIR_BUFFER(a6),a4
        lea     (a4,d5.w),a3
.next_record:
        cmpa.l  a3,a4
        beq.s   .block_done
        bsr     directory_record
        tst.l   d0
        bne.s   .record_error
        cmpi.b  #SCAN_ANCESTORS,DIRECTORY_MODE(a6)
        bne.s   .advance
        move.w  ANCESTOR_MATCH(a6),d0
        cmp.w   CURRENT_PATH(a6),d0
        beq.s   .exact_ancestor
.advance:
        adda.w  #HDR_SIZE,a4
        bra.s   .next_record
.block_done:
        cmpi.l  #ERR_EOF,d4
        beq.s   .end_of_stream
        move.w  d7,d0
        movea.l a3,a0
        lea     DIR_BUFFER(a6),a1
        bsr     bytes_copy
        bra     .read
.end_of_stream:
        tst.w   d7
        bne.s   .bad_stream
        tst.b   DIRECTORY_MODE(a6)
        bne.s   .exact_ancestor
        bsr     directory_space
.exact_ancestor:
        moveq   #0,d4
        bra.s   .close
.record_error:
        move.l  d0,d4
        bra.s   .close
.bad_stream:
        moveq   #ERR_FERR,d4
.close:
        movea.l a5,a0
        moveq   #IOA_CLOS,d0
        trap    #2
        tst.l   d4
        beq.s   .finish
        move.l  d4,d0
.finish:
        tst.l   d0
        bne.s   .discard
        tst.b   DIRECTORY_MODE(a6)
        bne.s   .done                          ; no size probes during transfers
        move.l  d5,SECTORS_FREE(a6)
        move.l  d6,SECTORS_TOTAL(a6)
        bsr     directory_complete_sizes
        moveq   #0,d0
        bra.s   .done
.discard:
        move.l  d0,-(sp)
        lea     NEXT_LIST(a6),a2
        bsr     directory_free
        move.l  (sp)+,d0
.done:
        movem.l (sp)+,d4-d7/a2-a5
        rts

;------------------------------------------------------------------------------
; directory_space
; Input: A5 open directory at EOF, A6 state. Output: D5.L free and D6.L
; total 512-byte sectors, both zero if unavailable. Modifies D0-D3, A0-A1,
; DIR_BUFFER and CCR. The caller retains the channel and commits the counts
; only after close. A failed optional query must not fail the listing.
;------------------------------------------------------------------------------
directory_space:
        lea     DIR_BUFFER(a6),a1
        clr.w   IOI_ALLC(a1)                   ; reject a no-op driver response
        clr.l   IOI_TOTL(a1)
        clr.l   IOI_FREE(a1)
        movea.l a5,a0
        moveq   #0,d1
        moveq   #IO_TIMEOUT,d3
        moveq   #IOF_XINF,d0
        trap    #3
        tst.l   d0
        bne.s   .legacy
        lea     DIR_BUFFER(a6),a1
        move.w  IOI_ALLC(a1),d2
        beq.s   .legacy
        move.w  d2,d0
        andi.w  #SECTOR_BYTES-1,d0
        bne.s   .unknown                       ; no whole-sector conversion
        lsr.w   #8,d2
        lsr.w   #1,d2
        move.l  IOI_TOTL(a1),d6
        move.l  IOI_FREE(a1),d5
        cmp.l   d6,d5
        bhi.s   .unknown
        move.l  d6,d0
        bsr.s   directory_sectors
        move.l  d0,d6
        beq.s   .unknown
        move.l  d5,d0                          ; free cannot exceed the checked total
        bsr.s   directory_sectors
        move.l  d0,d5
        rts
.legacy:
        movea.l a5,a0
        lea     DIR_BUFFER(a6),a1
        moveq   #0,d1
        moveq   #IO_TIMEOUT,d3
        moveq   #IOF_MINF,d0
        trap    #3
        tst.l   d0
        bne.s   .unknown
        moveq   #0,d6
        move.w  d1,d6
        beq.s   .unknown
        clr.w   d1
        swap    d1
        move.l  d1,d5
        cmp.l   d6,d5
        bhi.s   .unknown
        ; Older SNL servers cap the legacy counts for signed BASIC DIR.
        cmpi.w  #32767,d6
        bne.s   .done
        move.l  DIR_BUFFER(a6),d0
        lsr.l   #8,d0
        cmpi.l  #'SNL',d0
        bne.s   .done
.unknown:
        moveq   #0,d5
        moveq   #0,d6
.done:
        rts

;------------------------------------------------------------------------------
; directory_sectors
; Input: D0.L unsigned allocation count, D2.W sectors per unit.
; Output: D0.L sectors or zero on overflow. Modifies D1 and CCR.
; Multiply the two halves separately on the 68000. Check both the high
; partial product and the carry from adding the low partial product.
;------------------------------------------------------------------------------
directory_sectors:
        move.l  d0,d1
        swap    d0
        mulu    d2,d0
        swap    d0
        tst.w   d0
        bne.s   .overflow
        mulu    d2,d1
        add.l   d1,d0
        bcc.s   .done
.overflow:
        moveq   #0,d0
.done:
        rts

;------------------------------------------------------------------------------
; directory_check_path
; Input: A0 counted directory path ending in '_', D0.W physical device
; prefix length, A6 state. Output: D0.L status. Modifies D0-D3, A0-A1
; and CCR. Restores the path length on all paths. Some drivers accept a
; partial name by opening an ancestor, so verify the entire nonroot name.
;------------------------------------------------------------------------------
directory_check_path:
        cmp.w   (a0),d0
        beq.s   .valid
        move.l  a0,-(sp)
        subq.w  #1,(a0)
        lea     DIR_BUFFER(a6),a1
        moveq   #HDR_NAME,d2
        bsr     directory_read_header
        movea.l (sp)+,a0
        addq.w  #1,(a0)
        tst.l   d0
        bne.s   .done
        cmpi.w  #HDR_TYPE+1,d1
        blo.s   .invalid
        cmpi.b  #TYPE_DIR,DIR_BUFFER+HDR_TYPE(a6)
        bne.s   .invalid
.valid:
        moveq   #0,d0
.done:
        rts
.invalid:
        moveq   #ERR_FDNF,d0
        rts

;------------------------------------------------------------------------------
; directory_record
; Input: A4 validated buffer with 64 readable bytes, A6 state. Output:
; D0.L status. Modifies D0-D3, A0-A1 and CCR. Appends a valid immediate row
; to the appropriate staging array, leaving unused slots out of the list.
;------------------------------------------------------------------------------
directory_record:
        tst.l   HDR_LENGTH(a4)
        beq     .skip
        move.w  HDR_NAME_LEN(a4),d0
        beq     .skip
        cmpi.w  #NAME_MAX,d0
        bhi     .bad_record
        tst.b   DIRECTORY_MODE(a6)
        beq.s   .listing
        cmpi.b  #SCAN_TRANSFER,DIRECTORY_MODE(a6)
        beq.s   .listing
        cmpi.b  #SCAN_ANCESTORS,DIRECTORY_MODE(a6)
        beq     directory_ancestor_record
        bra     directory_config_record
.listing:
        movem.l d4-d6/a2-a3,-(sp)
        move.w  d0,d6
        move.w  NEXT_PATH(a6),d4
        moveq   #0,d0
        move.b  NEXT_ROOT(a6),d0
        sub.w   d0,d4                           ; prefix length without the device
        lea     HDR_NAME(a4),a3
        beq.s   .append
        cmp.w   d4,d6
        bls.s   .outside
        lea     NEXT_PATH+2(a6),a0
        adda.w  d0,a0
        movea.l a3,a1
        move.w  d4,d1
        bsr     name_prefix_equal
        tst.l   d0
        bne.s   .outside
        sub.w   d4,d6
        adda.w  d4,a3
.append:
        lea     NEXT_LIST+LIST_DIRS(a6),a2
        cmpi.b  #TYPE_DIR,HDR_TYPE(a4)
        beq.s   .reserve
        lea     NEXT_LIST+LIST_FILES(a6),a2
.reserve:
        bsr     directory_reserve_row
        tst.l   d0
        bne.s   .record_done
        move.l  HDR_DATE(a4),ROW_DATE(a1)
        move.b  HDR_TYPE(a4),ROW_TYPE(a1)
        move.b  d6,ROW_NAME_LEN(a1)
        clr.l   ROW_PICK(a1)
        move.l  HDR_LENGTH(a4),d0
        subi.l  #HDR_SIZE,d0
        bcc.s   .save_size
        ; A few host-backed drivers return short nonstandard lengths. Read
        ; the payload size after closing the directory, including on SNL.
        moveq   #SIZE_UNKNOWN,d0
.save_size:
        move.l  d0,ROW_BYTES(a1)
        lea     ROW_NAME(a1),a1
        movea.l a3,a0
        move.w  d6,d0
        bsr     bytes_copy
.outside:
        moveq   #0,d0
.record_done:
        movem.l (sp)+,d4-d6/a2-a3
        rts
.skip:
        moveq   #0,d0
        rts
.bad_record:
        moveq   #ERR_FERR,d0
        rts

;------------------------------------------------------------------------------
; directory_ancestor_record
; Input: A4 valid stream record, D0.W its name length, A6 state with the
; verified parent in NEXT_PATH and the destination in CURRENT_PATH.
; Output: D0.L zero and the best matching immediate child in ANCESTOR_MATCH.
; Modifies D0-D3, A0-A1 and CCR. The underscore following the complete child
; name is a boundary. Its other underscores belong to the name.
;------------------------------------------------------------------------------
directory_ancestor_record:
        cmpi.b  #TYPE_DIR,HDR_TYPE(a4)
        bne.s   .done
        moveq   #0,d2
        move.b  ROOT_LENGTH(a6),d2
        move.w  d0,d3
        add.w   d2,d3
        addq.w  #1,d3
        cmp.w   CURRENT_PATH(a6),d3
        bhi.s   .done
        cmp.w   NEXT_PATH(a6),d3
        bls.s   .done
        cmp.w   ANCESTOR_MATCH(a6),d3
        bls.s   .done
        lea     CURRENT_PATH(a6),a0
        cmpi.b  #'_',1(a0,d3.w)
        bne.s   .done
        lea     2(a0,d2.w),a0
        lea     HDR_NAME(a4),a1
        move.w  d3,-(sp)
        move.w  d0,d1
        bsr     name_prefix_equal
        move.w  (sp)+,d3
        tst.l   d0
        bne.s   .done
        move.w  d3,ANCESTOR_MATCH(a6)
.done:
        moveq   #0,d0
        rts

;------------------------------------------------------------------------------
; directory_config_record
; Input: A4 valid parent directory record, D0.W its name length, NEXT_ROOT
; physical prefix length, CONFIG_DIRECTORY counted proposed settings folder.
; Output: ERR_FEX if the record could be moved by MAKE_DIR, zero otherwise.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
directory_config_record:
        moveq   #0,d2
        move.b  NEXT_ROOT(a6),d2
        lea     CONFIG_DIRECTORY(a6),a0
        move.w  (a0),d1
        sub.w   d2,d1
        cmp.w   d1,d0
        blo.s   .free
        lea     2(a0,d2.w),a0
        lea     HDR_NAME(a4),a1
        bsr     name_prefix_equal
        tst.l   d0
        bne.s   .free
        moveq   #ERR_FEX,d0
        rts
.free:
        moveq   #0,d0
        rts

;------------------------------------------------------------------------------
; directory_reserve_row
; Input: A2 staging vector. Output: D0.L status, A1 reserved row on success.
; Modifies D0-D3, A0-A1 and CCR. Allocation failure leaves the old table
; owned by the descriptor. The final possible capacity is 65,535 rows.
;------------------------------------------------------------------------------
directory_reserve_row:
        move.w  VEC_COUNT(a2),d0
        cmp.w   VEC_CAP(a2),d0
        blo.s   .slot
        cmpi.w  #VEC_MAX_CAP,d0
        beq.s   .full
        bsr.s   directory_grow
        tst.l   d0
        bne.s   .done
.slot:
        move.w  VEC_COUNT(a2),d0
        addq.w  #1,VEC_COUNT(a2)
        mulu    #ROW_SIZE,d0
        movea.l VEC_DATA(a2),a1
        adda.l  d0,a1
        moveq   #0,d0
.done:
        rts
.full:
        moveq   #ERR_ORNG,d0
        rts

;------------------------------------------------------------------------------
; directory_grow
; Input: A2 non-maximal staging vector. Output: D0.L status. Modifies
; D0-D3, A0-A1 and CCR. Allocate first, copy initialized words, then free
; the previous array. Retry with the exact next capacity on low memory.
;------------------------------------------------------------------------------
directory_grow:
        movem.l d4/a3,-(sp)
        move.w  VEC_CAP(a2),d4
        beq.s   .first_capacity
        add.w   d4,d4
        bcc.s   .allocate
        move.w  #VEC_MAX_CAP,d4
        bra.s   .allocate
.first_capacity:
        moveq   #VEC_FIRST_CAP,d4
.allocate:
        move.w  d4,d1
        mulu    #ROW_SIZE,d1
        bsr     heap_allocate
        tst.l   d0
        beq.s   .copy_old
        cmpi.l  #ERR_IMEM,d0
        bne.s   .done
        move.w  VEC_COUNT(a2),d1
        addq.w  #1,d1
        cmp.w   d4,d1
        beq.s   .done
        move.w  d1,d4
        bra.s   .allocate
.copy_old:
        movea.l a0,a3
        movea.l a0,a1
        move.l  VEC_DATA(a2),d0
        beq.s   .save
        movea.l d0,a0
        move.w  VEC_COUNT(a2),d0
        mulu    #ROW_SIZE/2,d0
        subq.l  #1,d0
.copy_word:
        move.w  (a0)+,(a1)+
        subq.l  #1,d0
        bpl.s   .copy_word
        movea.l VEC_DATA(a2),a0
        bsr     heap_release
.save:
        move.l  a3,VEC_DATA(a2)
        move.w  d4,VEC_CAP(a2)
.done:
        movem.l (sp)+,d4/a3
        rts

;------------------------------------------------------------------------------
; directory_complete_sizes
; Input: A6 state with a closed, successfully scanned NEXT_LIST. Output:
; updates short nonstandard file sizes where a header is readable and
; returns the largest known payload size in D1.L. Unreadable sizes stay
; unknown. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
directory_complete_sizes:
        movem.l d4-d5/a4,-(sp)
        moveq   #0,d5
        move.w  NEXT_LIST+LIST_FILES+VEC_COUNT(a6),d4
        beq.s   .done
        movea.l NEXT_LIST+LIST_FILES+VEC_DATA(a6),a4
.next_file:
        move.l  ROW_BYTES(a4),d0
        cmpi.l  #SIZE_UNKNOWN,d0
        bne.s   .known
        lea     DIR_BUFFER(a6),a1
        lea     NEXT_PATH(a6),a0
        move.w  (a0)+,d0
        moveq   #0,d2
        move.b  ROW_NAME_LEN(a4),d2
        move.w  d0,d1
        add.w   d2,d1
        move.w  d1,(a1)+
        bsr     bytes_copy
        move.w  d2,d0
        lea     ROW_NAME(a4),a0
        bsr     bytes_copy
        lea     DIR_BUFFER(a6),a0
        bsr.s   directory_payload_size
        move.l  d0,ROW_BYTES(a4)
        cmpi.l  #SIZE_UNKNOWN,d0
        beq.s   .advance
.known:
        cmp.l   d5,d0
        bls.s   .advance
        move.l  d0,d5
.advance:
        adda.w  #ROW_SIZE,a4
        subq.w  #1,d4
        bne.s   .next_file
.done:
        move.l  d5,d1
        movem.l (sp)+,d4-d5/a4
        rts

;------------------------------------------------------------------------------
; directory_payload_size
; Input: A0 counted path, A6 state. Output: D0.L payload length or
; SIZE_UNKNOWN if the driver cannot supply it. Modifies D0-D3, A0-A1,
; DIR_BUFFER after the path scratch area and CCR. No retained channel.
;------------------------------------------------------------------------------
directory_payload_size:
        lea     DIR_BUFFER+PATH_SIZE(a6),a1
        moveq   #HDR_NAME,d2
        bsr.s   directory_read_header
        tst.l   d0
        bne.s   .unknown
        cmpi.w  #4,d1
        blo.s   .unknown
        move.l  DIR_BUFFER+PATH_SIZE(a6),d0
        rts
.unknown:
        moveq   #SIZE_UNKNOWN,d0
        rts

;------------------------------------------------------------------------------
; directory_read_header
; Input: A0 counted file path, A1 output buffer, D2.W requested bytes.
; Output: D0.L status, D1.W bytes read. Modifies D0-D3, A0-A1 and CCR.
; The shared channel is closed even when the header read fails.
;------------------------------------------------------------------------------
directory_read_header:
        ; Keep the requested size across OPEN and the actual size across
        ; CLOSE. JS ROMs can otherwise reject an existing directory.
        movem.l d2/a1,-(sp)
        moveq   #JOB_CURRENT,d1
        moveq   #OPEN_SHARED,d3
        moveq   #IOA_OPEN,d0
        trap    #2
        movem.l (sp)+,d2/a1
        tst.l   d0
        bne.s   .done
        moveq   #0,d1
        moveq   #IOF_RHDR,d0
        bsr     action_io
        move.l  d1,-(sp)
        bsr     action_close
        move.l  (sp)+,d1
        tst.l   d0
.done:
        rts

;------------------------------------------------------------------------------
; directory_free
; Input: A2 directory listing. Output: both vectors empty. Preserves A2.
; Modifies D0-D3, A0-A1 and CCR. Releases each array owned by the listing.
;------------------------------------------------------------------------------
directory_free:
        bsr     vector_free
        adda.w  #LIST_FILES,a2
        bsr     vector_free
        suba.w  #LIST_FILES,a2
        rts

;------------------------------------------------------------------------------
; directory_count
; Input: A6 state. Output: D0.L count of both classes in CURRENT_LIST.
; Modifies D0-D1 and CCR.
;------------------------------------------------------------------------------
directory_count:
        moveq   #0,d0
        moveq   #0,d1
        move.w  CURRENT_LIST+LIST_DIRS+VEC_COUNT(a6),d0
        move.w  CURRENT_LIST+LIST_FILES+VEC_COUNT(a6),d1
        add.l   d1,d0
        rts

;------------------------------------------------------------------------------
; directory_row_at
; Input: D0.L row index (directories first), A6 state. Output: A2 row or
; zero when outside the list. Modifies D0-D1, A2 and CCR.
;------------------------------------------------------------------------------
directory_row_at:
        lea     CURRENT_LIST(a6),a2

;------------------------------------------------------------------------------
; directory_list_row
; Input: A2 list descriptor, D0.L index. Output: A2 row or zero if missing.
; Modifies D0-D1, A2 and CCR. Directories precede files.
;------------------------------------------------------------------------------
directory_list_row:
        moveq   #0,d1
        move.w  LIST_DIRS+VEC_COUNT(a2),d1
        cmp.l   d1,d0
        blo.s   .found
        sub.l   d1,d0
        adda.w  #LIST_FILES,a2
        move.w  VEC_COUNT(a2),d1
        cmp.l   d1,d0
        bhs.s   .missing
.found:
        mulu    #ROW_SIZE,d0
        movea.l VEC_DATA(a2),a2
        adda.l  d0,a2
        rts
.missing:
        suba.l  a2,a2
        rts

;------------------------------------------------------------------------------
; counted_name_equal
; Input: A0/A1 counted native names. Output: D0.L zero if equal. Changes
; D0-D3, A0-A1 and CCR. Both lengths must match before comparing bytes.
;------------------------------------------------------------------------------
counted_name_equal:
        moveq   #1,d0
        move.w  (a0)+,d1
        cmp.w   (a1)+,d1
        bne.s   .done
        tst.w   d1
        bne.s   name_prefix_equal
        moveq   #0,d0
.done:
        rts

;------------------------------------------------------------------------------
; name_prefix_equal
; Input: A0 and A1 known-readable name bytes, D1.W nonzero length. Output:
; D0.L zero if equal, one otherwise. Modifies D0-D3, A0-A1 and CCR.
; The original spelling is retained in the directory row.
;------------------------------------------------------------------------------
name_prefix_equal:
        subq.w  #1,d1
.next_byte:
        move.b  (a0)+,d2
        move.b  (a1)+,d3
        cmp.b   d3,d2
        beq.s   .next
        move.b  d2,d0
        bsr.s   name_fold
        move.b  d0,d2
        move.b  d3,d0
        bsr.s   name_fold
        cmp.b   d0,d2
        bne.s   .different
.next:
        dbra    d1,.next_byte
        moveq   #0,d0
        rts
.different:
        moveq   #1,d0
        rts

;------------------------------------------------------------------------------
; name_fold
; Input: D0.B QL character. Output: D0.B folded character. Modifies D0.B
; and CCR. QL accented uppercase letters use the range from QLbits' LS.
;------------------------------------------------------------------------------
name_fold:
        cmpi.b  #'A',d0
        blo.s   .done
        cmpi.b  #'Z',d0
        bhi.s   .accented
        addi.b  #32,d0
        rts
.accented:
        cmpi.b  #$a0,d0
        blo.s   .done
        cmpi.b  #$aa,d0
        bhi.s   .done
        subi.b  #32,d0
.done:
        rts

;------------------------------------------------------------------------------
; directory_sort
; Input: A6 state with CURRENT_LIST and selected order.
; Output: sorts each group in place. Modifies D0-D3, A0-A1 and CCR.
; Sorting the two vectors independently keeps directories first in either order.
;------------------------------------------------------------------------------
directory_sort:
        move.l  a2,-(sp)
        lea     CURRENT_LIST+LIST_DIRS(a6),a2
        bsr.s   directory_sort_vector
        lea     CURRENT_LIST+LIST_FILES(a6),a2
        bsr.s   directory_sort_vector
        movea.l (sp)+,a2
        rts

;------------------------------------------------------------------------------
; directory_sort_vector
; Input: A2 vector, A6 state. Output: rows in the selected order.
; Modifies D0-D3, A0-A1 and CCR. Shell sort uses Knuth's gap sequence and
; one temporary row, with no heap allocation and no recursion.
;------------------------------------------------------------------------------
directory_sort_vector:
        movem.l d4-d7/a2-a5,-(sp)
        lea     -ROW_SIZE(sp),sp
        moveq   #0,d7
        move.w  VEC_COUNT(a2),d7
        cmpi.w  #2,d7
        blo     .done
        movea.l VEC_DATA(a2),a4
        moveq   #1,d4
.next_gap:
        move.w  d4,d0
        mulu    #3,d0
        addq.l  #1,d0
        cmp.l   d7,d0
        bhs.s   .pass
        move.w  d0,d4
        bra.s   .next_gap
.pass:
        move.w  d4,d5
        mulu    #ROW_SIZE,d5
        move.w  d4,d6
        lea     (a4,d5.l),a5
.insert:
        movea.l a5,a3
        suba.l  d5,a3
        movea.l a3,a0
        movea.l a5,a1
        bsr     directory_compare
        tst.l   d0
        ble.s   .advance

        movea.l a5,a0
        movea.l sp,a1
        moveq   #ROW_SIZE,d0
        bsr     bytes_copy
        movea.l a5,a2
.shift:
        movea.l a3,a0
        movea.l a2,a1
        moveq   #ROW_SIZE,d0
        bsr     bytes_copy
        movea.l a3,a2
        suba.l  d5,a3
        cmpa.l  a4,a3
        blo.s   .store
        movea.l a3,a0
        movea.l sp,a1
        bsr     directory_compare
        tst.l   d0
        bgt.s   .shift
.store:
        movea.l sp,a0
        movea.l a2,a1
        moveq   #ROW_SIZE,d0
        bsr     bytes_copy
.advance:
        adda.w  #ROW_SIZE,a5
        addq.w  #1,d6
        cmp.w   d7,d6
        blo.s   .insert
        moveq   #0,d0
        move.w  d4,d0
        divu    #3,d0
        move.w  d0,d4
        bne.s   .pass
.done:
        lea     ROW_SIZE(sp),sp
        movem.l (sp)+,d4-d7/a2-a5
        rts

;------------------------------------------------------------------------------
; directory_compare
; Input: A0/A1 cached rows, A6 sort order. Output: D0.L negative, zero or
; positive according to the selected order. Modifies D0-D3, A0-A1 and CCR.
; Numeric keys use unsigned comparisons and fall back to case-folded names.
;------------------------------------------------------------------------------
directory_compare:
        move.b  SORT_COLUMN(a6),d0
        beq.s   .name
        cmpi.b  #SORT_SIZE,d0
        bne.s   .date
        move.l  ROW_BYTES(a0),d2
        cmp.l   ROW_BYTES(a1),d2
        bra.s   .numeric
.date:
        move.l  ROW_DATE(a0),d2
        cmp.l   ROW_DATE(a1),d2
.numeric:
        blo.s   .less
        bhi.s   .greater
.name:
        moveq   #0,d2
        moveq   #0,d3
        move.b  ROW_NAME_LEN(a0),d2
        move.b  ROW_NAME_LEN(a1),d3
        lea     ROW_NAME(a0),a0
        lea     ROW_NAME(a1),a1
.letter:
        tst.w   d2
        beq.s   .left_end
        tst.w   d3
        beq.s   .greater
        move.b  (a0)+,d0
        bsr     name_fold
        move.b  d0,d1
        move.b  (a1)+,d0
        bsr     name_fold
        cmp.b   d0,d1
        blo.s   .less
        bhi.s   .greater
        subq.w  #1,d2
        subq.w  #1,d3
        bra.s   .letter
.left_end:
        tst.w   d3
        bne.s   .less
        moveq   #0,d0
        rts
.less:
        moveq   #-1,d0
        bra.s   .direction
.greater:
        moveq   #1,d0
.direction:
        tst.b   SORT_DESC(a6)
        beq.s   .done
        neg.l   d0
.done:
        rts
