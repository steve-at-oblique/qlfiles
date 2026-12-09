;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_copy.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Regular file copy adapted from QLbits cp_asm. Retains the source channel
; during replacement and publishes only a complete, flushed staging file.
;==============================================================================

COPY_STAGE      equ     0
COPY_BACKUP     equ     COPY_STAGE+PATH_SIZE
COPY_HEADER     equ     COPY_BACKUP+PATH_SIZE
COPY_BUFFER     equ     COPY_HEADER+HDR_SIZE
COPY_BLOCK      equ     4096
COPY_WORK_SIZE  equ     COPY_BUFFER+COPY_BLOCK
COPY_PROGRESS   equ     128*1024
COPY_TEMP_LEN   equ     5

;------------------------------------------------------------------------------
; transfer_allocate / transfer_release
; Input: A6 state. Output: D0.L heap status and transfer workspace owned
; by the job on success; release frees and clears it. Modifies D0-D3,
; A0-A1 and CCR.
;------------------------------------------------------------------------------
transfer_allocate:
        move.l  #COPY_WORK_SIZE,d1
        moveq   #JOB_CURRENT,d2
        moveq   #SMS_ACHP,d0
        trap    #1
        tst.l   d0
        bne.s   .done
        move.l  a0,TRANSFER_WORK(a6)
.done:
        rts

transfer_release:
        movea.l TRANSFER_WORK(a6),a0
        clr.l   TRANSFER_WORK(a6)
        moveq   #SMS_RCHP,d0
        trap    #1
        rts

;------------------------------------------------------------------------------
; transfer_copy_file
; Input: A4 source/destination frame, D4.L zero if destination was absent,
; A6 state with workspace. Output: D0.L status. Modifies D0-D3, A0-A1 and
; CCR. Holds the shared source open through destination CLOSE. Replacing a
; file also holds the old destination exclusively through publish/rollback.
;------------------------------------------------------------------------------
transfer_copy_file:
        movem.l d4-d7/a2-a3/a5,-(sp)
        lea     TF_SOURCE(a4),a0
        moveq   #OPEN_SHARED,d3
        bsr     config_open
        tst.l   d0
        bne     .done
        movea.l a0,a3
        bsr     copy_read_header
        tst.l   d0
        bne     .close_source
        tst.l   d4
        bne.s   .replace
        lea     TF_DEST(a4),a0
        moveq   #OPEN_NEW,d3
        bsr     config_open
        tst.l   d0
        bne     .close_source
        bsr     copy_write_file
        tst.l   d0
        bne.s   .incomplete
        lea     TF_DEST(a4),a0
        bsr     copy_verify_typed
        tst.l   d0
        beq     .close_source
.incomplete:
        lea     TF_DEST(a4),a0
        bsr     copy_remove
        bra     .close_source
.replace:
        lea     TF_DEST(a4),a0
        moveq   #OPEN_EXCLUSIVE,d3
        bsr     config_open
        tst.l   d0
        bne     .close_source
        movea.l a0,a2
        lea     DIR_BUFFER(a6),a1
        bsr     copy_get_header
        tst.l   d0
        bne.s   .close_old
        cmpi.b  #TYPE_DIR,DIR_BUFFER+HDR_TYPE(a6)
        beq.s   .type_error
        bsr     copy_open_stage
        tst.l   d0
        bne.s   .close_old
        bsr     copy_write_file
        tst.l   d0
        bne.s   .remove_stage
        movea.l TRANSFER_WORK(a6),a0
        bsr     copy_verify_typed
        tst.l   d0
        bne.s   .remove_stage
        bsr     copy_replace_file
        bra.s   .close_source
.type_error:
        move.l  #TRANSFER_TYPE,d0
        bra.s   .close_old
.remove_stage:
        movea.l TRANSFER_WORK(a6),a0
        bsr     copy_remove
.close_old:
        movea.l a2,a0
        bsr     action_close
.close_source:
        movea.l a3,a0
        bsr     action_close
.done:
        movem.l (sp)+,d4-d7/a2-a3/a5
        rts

;------------------------------------------------------------------------------
; copy_verify_typed
; Input: A0 just-closed path, A6 source header in the working buffer.
; Output: D0.L status. Modifies D0-D3, A0-A1 and CCR. Some plain-file
; drivers accept SHDR but discard the file type or job data size on close.
; Read a typed file back before publishing it or deleting the source.
;------------------------------------------------------------------------------
copy_verify_typed:
        movea.l TRANSFER_WORK(a6),a1
        tst.b   COPY_HEADER+HDR_TYPE(a1)
        beq.s   .valid
        lea     DIR_BUFFER(a6),a1
        moveq   #HDR_PORTABLE,d2
        bsr     directory_read_header
        tst.l   d0
        bne.s   .done
        cmpi.w  #HDR_PORTABLE,d1
        blo.s   .lost
        movea.l TRANSFER_WORK(a6),a1
        move.b  COPY_HEADER+HDR_TYPE(a1),d1
        cmp.b   DIR_BUFFER+HDR_TYPE(a6),d1
        bne.s   .lost
        move.l  COPY_HEADER+HDR_DATA(a1),d1
        cmp.l   DIR_BUFFER+HDR_DATA(a6),d1
        bne.s   .lost
        move.l  COPY_HEADER+HDR_EXTRA(a1),d1
        cmp.l   DIR_BUFFER+HDR_EXTRA(a6),d1
        bne.s   .lost
        move.l  COPY_HEADER+HDR_LENGTH(a1),d1
        cmp.l   DIR_BUFFER+HDR_LENGTH(a6),d1
        bne.s   .lost
.valid:
        moveq   #0,d0
.done:
        rts
.lost:
        move.l  #TRANSFER_HEADER,d0
        rts

;------------------------------------------------------------------------------
; copy_write_file
; Input: A0 new output channel, A3 input, A6 copy workspace, D5.W source
; header length. Output: D0.L status. Modifies D0-D3, D6, A0-A1, A5 and
; CCR. Owns the output channel until CLOSE. Write portable metadata
; before payload and optional dates/version after FLUSH.
;------------------------------------------------------------------------------
copy_write_file:
        movea.l a0,a5
        movea.l TRANSFER_WORK(a6),a1
        lea     COPY_HEADER(a1),a1
        moveq   #HDR_PORTABLE,d2
        moveq   #0,d1
        moveq   #IOF_SHDR,d0
        bsr     action_io
        tst.l   d0
        bne.s   .close
        movea.l TRANSFER_WORK(a6),a1
        move.l  COPY_HEADER+HDR_LENGTH(a1),d6
        move.l  #COPY_PROGRESS,TRANSFER_TICK(a6)
        move.l  d6,TRANSFER_BYTES(a6)
        bsr     transfer_progress
        bsr.s   copy_payload
        tst.l   d0
        bne.s   .close
        movea.l a5,a0
        moveq   #IOF_FLUSH,d0
        bsr     action_io
        tst.l   d0
        bne.s   .close
        cmpi.w  #HDR_SIZE,d5
        blo.s   .close
        bsr     copy_metadata
.close:
        movea.l a5,a0
        bra     action_close

;------------------------------------------------------------------------------
; copy_get_header / copy_read_header
; Input: Get takes A0 channel and A1 buffer. Read takes A3 input channel
; and A6 copy workspace, returning D5.W header bytes. Output: D0.L status.
; Modifies D0-D3, A0-A1 and CCR. Require the length, type and job data
; area size before trusting the source header.
;------------------------------------------------------------------------------
copy_read_header:
        movea.l a3,a0
        movea.l TRANSFER_WORK(a6),a1
        lea     COPY_HEADER(a1),a1
        bsr.s   copy_get_header
        tst.l   d0
        bne.s   .done
        move.w  d1,d5
        movea.l TRANSFER_WORK(a6),a1
        tst.l   COPY_HEADER+HDR_LENGTH(a1)
        bmi.s   .bad_header
        cmpi.b  #TYPE_DIR,COPY_HEADER+HDR_TYPE(a1)
        bne.s   .done
.bad_header:
        moveq   #ERR_FERR,d0
.done:
        rts

copy_get_header:
        moveq   #0,d1
        moveq   #HDR_SIZE,d2
        moveq   #IOF_RHDR,d0
        bsr     action_io
        tst.l   d0
        bne.s   .done
        cmpi.w  #HDR_PORTABLE,d1
        bhs.s   .done
        moveq   #ERR_FERR,d0
.done:
        rts

;------------------------------------------------------------------------------
; copy_payload
; Input: A3 source, A5 output, A6 workspace, D6.L source payload length.
; Output: D0.L status. Modifies D0-D3, D6, A0-A1 and CCR. Require a complete
; read and write for each block. Throttle repaint independently of chunk size.
;------------------------------------------------------------------------------
copy_payload:
        tst.l   d6
        beq.s   .complete
        move.l  #COPY_BLOCK,d2
        cmp.l   d2,d6
        bhs.s   .read
        move.l  d6,d2
.read:
        movea.l a3,a0
        movea.l TRANSFER_WORK(a6),a1
        lea     COPY_BUFFER(a1),a1
        moveq   #0,d1
        moveq   #IOB_FMUL,d0
        bsr     action_io
        tst.l   d0
        bne.s   .done
        cmp.w   d2,d1
        bne.s   .short
        movea.l a5,a0
        movea.l TRANSFER_WORK(a6),a1
        lea     COPY_BUFFER(a1),a1
        moveq   #0,d1
        moveq   #IOB_SMUL,d0
        bsr     action_io
        tst.l   d0
        bne.s   .done
        cmp.w   d2,d1
        bne.s   .short
        sub.l   d2,d6
        sub.l   d2,TRANSFER_TICK(a6)
        bhi.s   copy_payload
        move.l  #COPY_PROGRESS,TRANSFER_TICK(a6)
        move.l  d6,TRANSFER_BYTES(a6)
        bsr     transfer_progress
        bra.s   copy_payload
.complete:
        clr.l   TRANSFER_BYTES(a6)
        moveq   #0,d0
.done:
        rts
.short:
        moveq   #ERR_TRNS,d0
        rts

;------------------------------------------------------------------------------
; copy_metadata / copy_optional
; Input: A5 output channel, A6 workspace. Optional also takes D0 trap key,
; D1 metadata value and D2 date selector. Output: D0.L status. Modifies
; D0-D3, A0-A1 and CCR. An unimplemented optional trap is acceptable.
;------------------------------------------------------------------------------
copy_metadata:
        movea.l TRANSFER_WORK(a6),a1
        move.l  COPY_HEADER+HDR_DATE(a1),d1
        beq.s   .backup
        moveq   #0,d2
        moveq   #IOF_DATE,d0
        bsr.s   copy_optional
        tst.l   d0
        bne.s   .done
.backup:
        movea.l TRANSFER_WORK(a6),a1
        move.l  COPY_HEADER+HDR_BACKUP(a1),d1
        beq.s   .version
        moveq   #2,d2
        moveq   #IOF_DATE,d0
        bsr.s   copy_optional
        tst.l   d0
        bne.s   .done
.version:
        movea.l TRANSFER_WORK(a6),a1
        moveq   #0,d1
        move.w  COPY_HEADER+HDR_VERSION(a1),d1
        beq.s   .done
        moveq   #IOF_VERS,d0
        bra.s   copy_optional
.done:
        rts

copy_optional:
        movea.l a5,a0
        bsr     action_io
        cmpi.l  #ERR_NIMP,d0
        beq.s   .unsupported
        cmpi.l  #ERR_BPAR,d0
        bne.s   .done
.unsupported:
        moveq   #0,d0
.done:
        rts

;------------------------------------------------------------------------------
; copy_open_stage / copy_temp_path
; Input: A4 transfer frame, A6 workspace. Temp also takes A1 path buffer
; and D0.B 'c' (stage) or 'b' (backup). Output: D0.L status and owned A0
; stage channel, or A1 after the constructed temp path. Modifies D0-D3,
; A0-A1 and CCR. Root temp names also work when the target folder has
; no name space left for a temporary sibling.
;------------------------------------------------------------------------------
copy_open_stage:
        movea.l TRANSFER_WORK(a6),a1
        moveq   #'c',d0
        bsr.s   copy_temp_path
.retry:
        movea.l TRANSFER_WORK(a6),a0
        moveq   #OPEN_NEW,d3
        bsr     config_open
        cmpi.l  #ERR_FEX,d0
        bne.s   .done
        movea.l TRANSFER_WORK(a6),a1
        bsr.s   copy_next_temp
        bne.s   .retry
        moveq   #ERR_FEX,d0
.done:
        rts

copy_temp_path:
        move.w  d0,-(sp)
        lea     TF_DEST(a4),a0
        bsr     navigation_prefix
        move.w  d0,d1
        addq.w  #COPY_TEMP_LEN,d1
        move.w  d1,(a1)+
        addq.l  #2,a0
        bsr     bytes_copy
        move.w  (sp)+,d0
        move.b  #'q',(a1)+
        move.b  #'f',(a1)+
        move.b  d0,(a1)+
        move.b  #'0',(a1)+
        move.b  #'0',(a1)+
        rts

;------------------------------------------------------------------------------
; copy_next_temp
; Input: A1 counted temp path ending in two digits. Output: incremented
; suffix and Z set if all 100 names were tried. Modifies D0 and CCR.
;------------------------------------------------------------------------------
copy_next_temp:
        move.w  (a1),d0
        addq.b  #1,1(a1,d0.w)
        cmpi.b  #'9',1(a1,d0.w)
        bls.s   .more
        move.b  #'0',1(a1,d0.w)
        addq.b  #1,(a1,d0.w)
        cmpi.b  #'9'+1,(a1,d0.w)
        rts
.more:
        moveq   #1,d0
        rts

;------------------------------------------------------------------------------
; copy_replace_file
; Input: A2 owns old destination, finished closed stage in copy workspace,
; A4 transfer frame. Output: D0.L status. Modifies D0-D3, A0-A1, A5 and
; CCR. Move the old file aside, publish the stage, and close both. If
; publication fails, try to restore the old path before removing the stage.
; A failed restore or ambiguous close leaves the backup for recovery.
;------------------------------------------------------------------------------
copy_replace_file:
        movea.l TRANSFER_WORK(a6),a0
        moveq   #OPEN_EXCLUSIVE,d3
        bsr     config_open
        tst.l   d0
        bne.s   .remove_stage
        movea.l a0,a5
        movea.l TRANSFER_WORK(a6),a1
        lea     COPY_BACKUP(a1),a1
        moveq   #'b',d0
        bsr.s   copy_temp_path
.backup:
        movea.l TRANSFER_WORK(a6),a1
        lea     COPY_BACKUP(a1),a1
        movea.l a2,a0
        moveq   #IOF_RNAM,d0
        bsr     action_io
        tst.l   d0
        beq.s   .publish
        cmpi.l  #ERR_FEX,d0
        bne.s   .close_stage
        movea.l TRANSFER_WORK(a6),a1
        lea     COPY_BACKUP(a1),a1
        bsr.s   copy_next_temp
        bne.s   .backup
        moveq   #ERR_FEX,d0
        bra.s   .close_stage
.publish:
        movea.l a5,a0
        lea     TF_DEST(a4),a1
        moveq   #IOF_RNAM,d0
        bsr     action_io
        tst.l   d0
        bne.s   .restore
        movea.l a5,a0
        bsr     action_close
        movea.l a2,a0
        bsr     action_close
        tst.l   d0
        bne.s   .done
        movea.l TRANSFER_WORK(a6),a0
        lea     COPY_BACKUP(a0),a0
        moveq   #IOA_DELF,d0
        trap    #2
.done:
        rts
.restore:
        move.l  d0,-(sp)
        movea.l a2,a0
        lea     TF_DEST(a4),a1
        moveq   #IOF_RNAM,d0
        bsr     action_io
        move.l  (sp)+,d0
.close_stage:
        movea.l a5,a0
        bsr     action_close
.remove_stage:
        movea.l TRANSFER_WORK(a6),a0
        bsr.s   copy_remove
        movea.l a2,a0
        bra     action_close

;------------------------------------------------------------------------------
; copy_remove
; Input: A0 full path owned by this copy attempt, D0.L prior error.
; Output: prior error in D0.L. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
copy_remove:
        move.l  d0,-(sp)
        moveq   #IOA_DELF,d0
        trap    #2
        move.l  (sp)+,d0
        rts
