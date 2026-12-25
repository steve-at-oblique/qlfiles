;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_file.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Single-file actions, metadata display and independent QDOS job loading.
;==============================================================================

JOB_HEADER_SIZE equ     $68                    ; JCB end, immediately before code
JOB_SAVED_SP    equ     $5c-JOB_HEADER_SIZE     ; saved A7 relative to code
RUN_PRIORITY    equ     32
HOME_CALL_STR   equ     $c1000000              ; HOME Thing caller-supplied string

;------------------------------------------------------------------------------
; file_activate
; Input: A2 clicked row, D4.L index plus one, D5.W screen row, A6 state.
; Output: enters a folder, invokes the default action or opens the menu.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
file_activate:
        cmpi.b  #TYPE_DIR,ROW_TYPE(a2)
        beq     app_enter
        tst.b   LIST_STALE(a6)
        bne.s   .done
        bsr     file_resolve_row
        cmpi.b  #FILE_ASK,FILE_DEFAULT(a6)
        bne     file_default_action
        ; The first click already selected this row. Share the menu probe
        ; so a miss or a wildcard needs no second lookup.
        bsr.s   file_menu_items
        cmpi.b  #FILE_FI2,FILE_DEFAULT(a6)
        beq     fileinfo_open
        moveq   #POP_MENU_ONE,d2
        bra     popup_position_menu
.done:
        rts

;------------------------------------------------------------------------------
; file_menu_prepare / file_menu_items
; Items takes the resolved row and D1.L rule match from file_resolve_row.
; Input: A2 single selected file, A6 state. Output: available commands in
; display order. Drawing and clicking share this list. Modifies D0-D3,
; A0-A1 and CCR. The last five commands stay together for every file.
;------------------------------------------------------------------------------
file_menu_prepare:
        bsr     file_resolve_row
file_menu_items:
        cmpi.b  #TYPE_EXEC,ROW_TYPE(a2)
        beq.s   .start
        moveq   #0,d3
        bsr     fileinfo_call
.start:
        lea     FILE_MENU_ITEMS(a6),a0
        cmpi.b  #FILE_FI2,FILE_DEFAULT(a6)
        bne.s   .local
        move.b  #FILE_FI2,(a0)+
        move.b  #FILE_WITH,(a0)+
        bra.s   .manage
.local:
        cmpi.b  #FILE_SAVED,FILE_DEFAULT(a6)
        bne.s   .role
        move.b  #FILE_SAVED,(a0)+
        bra.s   .kind
.role:
        cmpi.b  #FILE_ASK,FILE_DEFAULT(a6)
        bhs.s   .kind
        move.b  #FILE_OPEN,(a0)+
.kind:
        cmpi.b  #TYPE_EXEC,ROW_TYPE(a2)
        bne.s   .with
        move.b  #FILE_RUN,(a0)+
        move.b  #FILE_PARAMS,(a0)+
        bra.s   .roles
.with:
        move.b  #FILE_WITH,(a0)+
        tst.l   d0
        bne.s   .roles
        move.b  #FILE_FI2,(a0)+
.roles:
        tst.l   FILE_VIEWER(a6)
        beq.s   .editor
        move.b  #FILE_VIEW,(a0)+
.editor:
        tst.l   FILE_EDITOR(a6)
        beq.s   .manage
        move.b  #FILE_EDIT,(a0)+
.manage:
        move.b  #FILE_CUT,(a0)+
        move.b  #FILE_COPY,(a0)+
        move.b  #FILE_RENAME,(a0)+
        move.b  #FILE_DELETE,(a0)+
        move.b  #FILE_INFO,(a0)+
        lea     FILE_MENU_ITEMS(a6),a1
        suba.l  a1,a0
        move.l  a0,d0
        move.b  d0,FILE_MENU_COUNT(a6)
        rts

;------------------------------------------------------------------------------
; file_menu_action / file_default_action / file_dispatch
; Input: D0.B file command (Menu), A6 resolved selection and ACTION_PATH
; (Default) or D0.B resolved command (Dispatch). Menu also builds the
; physical path. Modifies D0-D3, A0-A1 and CCR, plus D4/A2 for Menu.
;------------------------------------------------------------------------------
file_menu_action:
        move.w  d0,-(sp)
        bsr     selection_selected_row
        bsr     action_row_path
        move.w  (sp)+,d0
        cmpi.b  #FILE_INFO,d0
        beq     file_properties
        cmpi.b  #FILE_WITH,d0
        beq     apps_open_with
        cmpi.b  #FILE_PARAMS,d0
        bne.s   .dispatch
        bsr     parameters_begin
        move.w  #PARAM_MAX,EDIT_LIMIT(a6)
        moveq   #POP_RUN_PARAMS,d0
        bra     popup_dialog
.dispatch:
        cmpi.b  #FILE_OPEN,d0
        bne.s   file_dispatch
file_default_action:
        move.b  FILE_DEFAULT(a6),d0
file_dispatch:
        cmpi.b  #FILE_FI2,d0
        beq     fileinfo_open
        cmpi.b  #FILE_SAVED,d0
        bne.s   .plain
        lea     ACTION_PATH(a6),a0
        bsr     parameters_find
        bne.s   file_run_empty
        lea     PARAM_ARGS(a1),a1
        bra.s   file_run
.plain:
        cmpi.b  #FILE_RUN,d0
        beq.s   file_run_empty
        bsr.s   file_role_program
        bsr     association_launch
        bra.s   file_launch_result

;------------------------------------------------------------------------------
; file_role_program
; Input: D0.B resolved View or Edit command, A6 state. Output: A0 points to
; the selected path and template. Modifies A0 and CCR. The label and the
; launcher must use the same role, including an inherited fallback.
;------------------------------------------------------------------------------
file_role_program:
        movea.l FILE_VIEWER(a6),a0
        cmpi.b  #FILE_VIEW,d0
        beq.s   .done
        movea.l FILE_EDITOR(a6),a0
.done:
        rts

;------------------------------------------------------------------------------
; file_run_empty / file_run_params / file_run
; Input: A6 ACTION_PATH. Params takes EDIT_NAME, Run takes A1 counted command.
; Output: starts an independent job or shows the launch error. Restore the
; prompt's background before activation. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
file_run_empty:
        lea     empty_command(pc),a1
        bra.s   file_run
file_run_params:
        bsr     popup_close
        lea     EDIT_NAME(a6),a1
        lea     ACTION_PATH(a6),a0
        bsr     file_launch
        tst.l   d0
        bne.s   file_launch_result
        tst.b   PARAM_REMEMBER(a6)
        bne.s   .save
        tst.b   PARAM_EXISTED(a6)
        beq.s   .done
.save:
        ; Creating a missing settings directory uses ACTION_PATH as scratch.
        lea     ACTION_PATH(a6),a0
        lea     CONFIG_TARGET(a6),a1
        bsr     transfer_copy_path
        moveq   #CONFIG_PARAMS,d0
        bra     config_update
.done:
        rts
file_run:
        lea     ACTION_PATH(a6),a0
        bsr     file_launch

;------------------------------------------------------------------------------
; file_launch_result
; Input: D0.L status, A6 ACTION_PATH. Output: launch failure dialog on
; error. Modifies D0, D3 and CCR. Successful actions leave selection intact.
;------------------------------------------------------------------------------
file_launch_result:
        tst.l   d0
        beq.s   .done
        move.l  d0,ACTION_ERROR(a6)
        moveq   #POP_RUN_ERROR,d0
        bra     popup_dialog
.done:
        rts

;------------------------------------------------------------------------------
; file_new_instance
; Input: A6 browser state. Output: launches an independent
; copy or displays Run failed. Modifies D0-D3, A0-A1, ACTION_PATH and CCR.
; A QDOS -h launch uses the fixed executable leaf beside qf_ and passes
; the directory to the child. All other launches keep HOME and the original
; rectangle-only command. The stack buffer is private until file_launch
; copies it. Both qlfiles and qf_ plus its longest leaf need seven bytes.
;------------------------------------------------------------------------------
file_new_instance:
        lea     ACTION_PATH(a6),a1
        tst.b   HOME_OVERRIDE(a6)
        bne.s   .override
        bsr     config_home_file
        tst.l   d0
        bne.s   .missing
        tst.w   ACTION_PATH(a6)
        beq.s   .empty
        moveq   #INSTANCE_LEN,d1
        suba.w  #PATH_SIZE,sp
        bra.s   .launch
.override:
        tst.w   CONFIG_DIRECTORY(a6)
        beq.s   .empty
        suba.w  #PATH_SIZE,sp
        moveq   #0,d1
        move.b  HOME_OVERRIDE(a6),d1
        moveq   #.end-.leaf,d0
        add.w   d1,d0
        move.w  d0,(a1)+
        lea     CONFIG_DIRECTORY+2(a6),a0
        move.w  d1,d0
        bsr     bytes_copy
        lea     .leaf(pc),a0
        moveq   #.end-.leaf,d0
        bsr     bytes_copy
        lea     CONFIG_DIRECTORY+2(a6),a0
        movea.l sp,a1
        move.w  d1,d0
        bsr     bytes_copy
        addi.w  #INSTANCE_LEN,d1
.launch:
        move.l  WIN_RECT+RECT_X(a6),-(sp)
        move.l  WIN_RECT(a6),-(sp)
        bsr     instance_tag
        move.l  d0,-(sp)
        move.w  d1,-(sp)
        movea.l sp,a1
        lea     ACTION_PATH(a6),a0
        bsr     file_launch
        lea     INSTANCE_LEN+2+PATH_SIZE(sp),sp
        bra     file_launch_result
.leaf:
        dc.b    'qlfiles'
.end:
        even
.empty:
        moveq   #ERR_FDNF,d0
.missing:
        move.l  d0,-(sp)
        lea     job_name-2(pc),a0
        lea     ACTION_PATH(a6),a1
        bsr     transfer_copy_path
        move.l  (sp)+,d0
        bra     file_launch_result

;------------------------------------------------------------------------------
; file_launch
; Input: A0 fully qualified executable path, A1 counted command (0..32767
; bytes). Output: D0.L status, D1.L started job ID on success. Modifies D0-D3,
; A0-A1 and CCR. Uses the same shared channel for validation and loading.
; Owns the new job until activation succeeds; closes the file on every path.
; A2 holds the job code base, A3/A4 the command and path, A5 the file channel.
; D4 holds payload length, D5 the job ID, and D6 the rounded command length.
;------------------------------------------------------------------------------
file_launch:
        movem.l d4-d6/a2-a5,-(sp)
        movea.l a0,a4
        movea.l a1,a3
        moveq   #OPEN_SHARED,d3
        moveq   #JOB_CURRENT,d1
        moveq   #IOA_OPEN,d0
        trap    #2
        tst.l   d0
        bne     .done
        movea.l a0,a5
        lea     -HDR_PORTABLE(sp),sp
        movea.l sp,a1
        moveq   #0,d1
        moveq   #HDR_PORTABLE,d2
        moveq   #IOF_RHDR,d0
        bsr     action_io
        moveq   #0,d2
        move.b  HDR_TYPE(sp),d2
        move.l  HDR_LENGTH(sp),d4
        move.l  HDR_DATA(sp),d3
        lea     HDR_PORTABLE(sp),sp
        tst.l   d0
        bne.s   .close_only
        cmpi.w  #HDR_PORTABLE,d1
        blo.s   .bad_header
        cmpi.b  #TYPE_EXEC,d2
        bne.s   .not_exec
        cmpi.l  #2,d4
        blt.s   .bad_header
        tst.l   d3
        bmi.s   .bad_header

        ; Reserve the rounded command bytes as well as the two EXEC words.
        ; Include the JCB and rounding in the overflow check before SMS.CRJB.
        moveq   #0,d6
        move.w  (a3),d6
        addq.l  #1,d6
        bclr    #0,d6
        addq.l  #1,d3
        bvs.s   .bad_header
        bclr    #0,d3
        addq.l  #4,d3
        bvs.s   .bad_header
        add.l   d6,d3
        bvs.s   .bad_header
        move.l  d4,d2
        addq.l  #1,d2
        bvs.s   .bad_header
        bclr    #0,d2
        move.l  d2,d0
        add.l   d3,d0
        bvs.s   .bad_header
        addi.l  #JOB_HEADER_SIZE+8,d0
        bvs.s   .bad_header

        moveq   #0,d1                          ; Job 0 owns the independent job
        suba.l  a1,a1
        moveq   #SMS_CRJB,d0
        trap    #1
        tst.l   d0
        beq.s   .load
        bra.s   .close_only
.not_exec:
        move.l  #FILE_NOT_EXEC,d0
        bra.s   .close_only
.bad_header:
        moveq   #ERR_FERR,d0
.close_only:
        movea.l a5,a0
        bsr     action_close
        bra.s   .done
.load:
        move.l  d1,d5
        movea.l a0,a2
        movea.l a0,a1
        movea.l a5,a0
        move.l  d4,d2
        moveq   #-1,d3
        moveq   #IOF_LOAD,d0
        trap    #3
        tst.l   d0
        bne.s   .close_loaded
        suba.l  a2,a1
        cmpa.l  d4,a1
        beq.s   .close_loaded
        moveq   #ERR_EOF,d0
.close_loaded:
        movea.l a5,a0
        bsr     action_close
        bne.s   .remove

        movea.l JOB_SAVED_SP(a2),a1
        suba.l  d6,a1                         ; SMS.CRJB left two zero words
        move.l  a1,JOB_SAVED_SP(a2)
        clr.w   (a1)+                         ; no inherited channel IDs
        movea.l a3,a0
        move.w  (a0)+,d0
        move.w  d0,(a1)+
        bsr     bytes_copy
        move.l  d5,d1
        movea.l a4,a1
        bsr.s   file_set_home
        move.l  d5,d1
        moveq   #RUN_PRIORITY,d2
        moveq   #0,d3                         ; resume QL Files immediately
        moveq   #SMS_ACJB,d0
        trap    #1
        tst.l   d0
        beq.s   .started
.remove:
        move.l  d0,-(sp)
        move.l  d0,d3
        move.l  d5,d1
        moveq   #SMS_FRJB,d0
        trap    #1
        move.l  (sp)+,d0
        bra.s   .done
.started:
        move.l  d5,d1
.done:
        movem.l (sp)+,d4-d6/a2-a5
        rts

;------------------------------------------------------------------------------
; file_set_home
; Input: D1.L inactive job ID and A1 counted executable path. Output: best
; effort registration of its HOME filename, as for SMSQ/E EX. Modifies
; D0-D3, A0-A2 and CCR. Releases the Thing if acquired. EX also continues
; when HOME is unavailable.
;------------------------------------------------------------------------------
file_set_home:
        move.l  a1,-(sp)
        move.l  #HOME_CALL_STR,-(sp)
        move.l  d1,-(sp)
        lea     config_home_name(pc),a0
        moveq   #JOB_CURRENT,d1
        move.l  #'SETH',d2
        moveq   #0,d3
        moveq   #SMS_UTHG,d0
        bsr     thing_call
        tst.l   d0
        bne.s   .done
        movea.l a1,a0
        movea.l sp,a1
        jsr     TH_CODE(a0)
        lea     config_home_name(pc),a0
        moveq   #JOB_CURRENT,d1
        moveq   #SMS_FTHG,d0
        bsr     thing_call
.done:
        lea     12(sp),sp
        rts

;------------------------------------------------------------------------------
; file_properties
; Input: A6 state with ACTION_PATH and one selected file. Output: read-only
; snapshot or read error dialog. Modifies D0-D3, A0-A1 and CCR. The modal
; dialog holds DIR_BUFFER until dismissed, so no new directory scan uses it.
;------------------------------------------------------------------------------
file_properties:
        lea     ACTION_PATH(a6),a0
        lea     DIR_BUFFER(a6),a1
        moveq   #HDR_SIZE,d2
        bsr     directory_read_header
        tst.l   d0
        bne.s   .error
        cmpi.w  #HDR_PORTABLE,d1
        bhs.s   .dates
        moveq   #ERR_FERR,d0
.error:
        move.l  d0,ACTION_ERROR(a6)
        moveq   #POP_PROPERTIES_ERROR,d0
        bra     popup_dialog
.dates:
        cmpi.w  #HDR_SIZE,d1
        bhs.s   .show
        clr.l   DIR_BUFFER+HDR_BACKUP(a6)
        cmpi.w  #HDR_DATE+4,d1
        bhs.s   .show
        clr.l   DIR_BUFFER+HDR_DATE(a6)
.show:
        move.b  DIR_BUFFER+HDR_TYPE(a6),d0
        bsr     file_resolve_path
        moveq   #POP_PROPERTIES,d0
        bra     popup_dialog

;------------------------------------------------------------------------------
; file_menu_label
; Input: D0.W available command, A6 resolved file. Output: A1 counted label
; borrowed until the next TEXT_BUFFER use. Modifies D0-D3, A0-A1 and CCR.
; QL directory boundaries are ambiguous without opening the device. Use
; the last name component before an optional _exe for display only. Keep
; the complete path and original case for launching and Properties.
;------------------------------------------------------------------------------
file_menu_label:
        lea     fileinfo_label(pc),a1
        cmpi.w  #FILE_FI2,d0
        bne.s   .local
        rts
.local:
        cmpi.w  #FILE_OPEN,d0
        bne     association_action_name
        movem.l d4/a2,-(sp)
        move.b  FILE_DEFAULT(a6),d0
        bsr     file_role_program
        bsr     navigation_prefix
        move.w  (a0)+,d4
        sub.w   d0,d4
        lea     (a0,d0.w),a2                  ; validated nonempty device-relative name
        cmpi.w  #4,d4
        bls.s   .component
        lea     -4(a2,d4.w),a0
        lea     .exe(pc),a1
        moveq   #4,d1
        bsr     name_prefix_equal
        tst.l   d0
        bne.s   .component
        subq.w  #4,d4
.component:
        move.w  d4,d0
        subq.w  #1,d0                         ; keep at least one byte
.scan:
        beq.s   .found
        cmpi.b  #'_',-1(a2,d0.w)
        beq.s   .found
        subq.w  #1,d0
        bra.s   .scan
.found:
        adda.w  d0,a2
        sub.w   d0,d4
        lea     .view(pc),a0
        cmpi.b  #FILE_EDIT,FILE_DEFAULT(a6)
        bne.s   .prefix
        lea     .edit(pc),a0
.prefix:
        lea     TEXT_BUFFER+2(a6),a1
        moveq   #.edit-.view,d0
        bsr     bytes_copy
        movea.l a2,a0
        movea.l a1,a2
        move.w  d4,d0
        moveq   #MENU_COLS-BUTTON_LEFT-1-(.edit-.view),d1
        bsr     format_name
        addi.w  #.edit-.view,d0
        move.w  d0,TEXT_BUFFER(a6)
.upper:
        move.b  (a2),d0
        cmpi.b  #'a',d0
        blo.s   .next
        cmpi.b  #'z',d0
        bhi.s   .next
        subi.b  #32,(a2)
.next:
        addq.l  #1,a2
        cmpa.l  a1,a2
        blo.s   .upper
        lea     TEXT_BUFFER(a6),a1
        movem.l (sp)+,d4/a2
        rts
.exe:   dc.b    '_exe'
.view:  dc.b    'View With '
.edit:  dc.b    'Edit With '
        even

PROPERTY_PATH_COL equ   FORM_COLS-BUTTON_LEFT-PATH_MAX
PROPERTY_INFO_COL equ   11                      ; leaves room for Modified
PROPERTY_RIGHT  equ     31                      ; after the complete timestamp
PROPERTY_NUMBER equ     FORM_COLS-BUTTON_LEFT-10 ; full unsigned QDOS long

;------------------------------------------------------------------------------
; file_properties_draw
; Input: D4.W top row, D5.W height, D6.W origin, A6 selected file and
; snapshot. Output: read-only metadata with full paths and double-click
; action. Modifies D0-D5, A0-A2 and CCR. All values use the same header.
;------------------------------------------------------------------------------
file_properties_draw:
        lea     properties_label(pc),a1
        lea     dialog_done(pc),a2
        bsr     dialog_frame
        lea     DIR_BUFFER(a6),a2
        moveq   #INK_GREEN,d1
        bsr     window_ink
        addq.w  #2,d4
        lea     dialog_name_label(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        lea     dialog_path_label(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        bsr     dialog_rule
        addq.w  #1,d4
        lea     .size(pc),a1
        bsr     popup_line
        lea     .type(pc),a1
        moveq   #PROPERTY_RIGHT,d1
        bsr     dialog_label
        addq.w  #1,d4
        lea     .modified(pc),a1
        bsr     popup_line
        cmpi.b  #TYPE_EXEC,HDR_TYPE(a2)
        bne.s   .dates
        lea     .data(pc),a1
        moveq   #PROPERTY_RIGHT,d1
        bsr     dialog_label
.dates:
        addq.w  #1,d4
        lea     .backup(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        bsr     dialog_rule
        addq.w  #1,d4
        lea     apps_viewer(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        lea     apps_editor(pc),a1
        bsr     popup_line
        addq.w  #2,d4
        lea     apps_double_click(pc),a1
        moveq   #PROPERTY_RIGHT,d5
        cmpi.b  #FILE_SAVED,FILE_DEFAULT(a6)
        bne.s   .caption
        moveq   #BUTTON_LEFT+BUTTON_WIDTH+2,d5 ; fit full action beside Done
.caption:
        move.w  d5,d1
        bsr     dialog_label

        moveq   #INK_WHITE,d1
        bsr     window_ink
        moveq   #0,d0
        move.b  FILE_DEFAULT(a6),d0
        bsr     association_action_name
        moveq   #13,d1
        add.w   d5,d1
        bsr     dialog_label
        move.w  POPUP_ROW(a6),d4
        addq.w  #2,d4
        lea     SELECT_NAME(a6),a1
        moveq   #PROPERTY_PATH_COL,d1
        bsr     dialog_label
        addq.w  #1,d4
        addq.w  #PROPERTY_PATH_COL-BUTTON_LEFT,d6
        bsr     file_path_line
        subq.w  #PROPERTY_PATH_COL-BUTTON_LEFT,d6
        addq.w  #2,d4
        moveq   #0,d0
        move.b  HDR_TYPE(a2),d0
        bsr     file_property_number
        lea     TEXT_BUFFER(a6),a1
        move.l  HDR_LENGTH(a2),d0
        bsr     format_uint
        lea     file_bytes(pc),a0
        moveq   #6,d0
        bsr     bytes_copy
        bsr     file_property_info
        addq.w  #1,d4
        cmpi.b  #TYPE_EXEC,HDR_TYPE(a2)
        bne.s   .times
        move.l  HDR_DATA(a2),d0
        bsr     file_property_number
.times:
        move.l  HDR_DATE(a2),d0
        bsr     file_property_date
        addq.w  #1,d4
        move.l  HDR_BACKUP(a2),d0
        bsr     file_property_date
        addq.w  #2,d4
        movea.l FILE_VIEWER(a6),a1
        bsr.s   .program
        addq.w  #1,d4
        movea.l FILE_EDITOR(a6),a1
; A1 points to the selected path/template pair, or zero for an unset role.
.program:
        move.l  a1,d0
        bne.s   .show
        lea     .missing(pc),a1
.show:
        moveq   #PROPERTY_PATH_COL,d1
        bra     dialog_label

.size:  dc.w    4
        dc.b    'Size'
.type:  dc.w    9
        dc.b    'QDOS type',0
.data:  dc.w    9
        dc.b    'Dataspace',0
.modified:
        dc.w    8
        dc.b    'Modified'
.backup:
        dc.w    6
        dc.b    'Backup'
.missing:
        dc.w    1
        dc.b    '-',0
file_bytes: dc.b ' bytes'

;------------------------------------------------------------------------------
; file_property_number / file_property_date / file_property_info
; Input: D4.W row, D6.W dialog origin and A6 state. Number and Date take
; D0.L unsigned value or timestamp. Info takes A1 after the formatted text.
; Output: right-column number or left-column date, size or missing date.
; Modifies D0-D3, A0-A1 and CCR. Preserves the dialog origin.
;------------------------------------------------------------------------------
file_property_number:
        lea     TEXT_BUFFER(a6),a1
        bsr     format_uint
        moveq   #PROPERTY_NUMBER,d1
        bra     dialog_buffer

file_property_date:
        lea     TEXT_BUFFER(a6),a1
        tst.l   d0
        beq.s   .missing
        bsr     format_timestamp
        bra.s   file_property_info
.missing:
        move.b  #'-',(a1)+
file_property_info:
        moveq   #PROPERTY_INFO_COL,d1
        bra     dialog_buffer

;------------------------------------------------------------------------------
; file_path_line / file_path_text
; Input: A6 state, D4.W row, D6.W popup column. Use ACTION_PATH or supply
; A0 counted path at file_path_text. Output: full path with control bytes
; made visible. Modifies D0-D3, A0-A1, TEXT_BUFFER and CCR.
;------------------------------------------------------------------------------
file_path_line:
        lea     ACTION_PATH(a6),a0
file_path_text:
        move.w  (a0)+,d0
        lea     TEXT_BUFFER(a6),a1
        moveq   #PATH_MAX,d1
        bsr     format_name
        bra     popup_buffer

;------------------------------------------------------------------------------
; file_property_prefix
; Input: A0 counted label and A6 state. Output: copy to TEXT_BUFFER with
; A1 after the last byte. Modifies D0, A0-A1 and CCR.
;------------------------------------------------------------------------------
file_property_prefix:
        lea     TEXT_BUFFER(a6),a1
        move.w  (a0)+,d0
        bra     bytes_copy

empty_command:   dc.w 0
run_label:       dc.w 3
                 dc.b 'Run'
                 even
run_params_label: dc.w 22
                  dc.b 'Run with Parameters...'
properties_label: dc.w 10
                  dc.b 'Properties'
run_error_label: dc.w 10
                 dc.b 'Run failed'
properties_error_label: dc.w 22
                        dc.b 'Cannot read properties'
error_file_not_exec: dc.w 26
                     dc.b 'File is not a QDOS program'

;------------------------------------------------------------------------------
; file_resolve_row / file_resolve_path
; Input: A2 selected row, or D0.B header type with ACTION_PATH already set.
; Output: A6 physical path, roles and effective default. Modifies D0-D3,
; A0-A1 and CCR. For data, D1.L is zero if no QL Files rule matched.
;------------------------------------------------------------------------------
file_resolve_row:
        bsr     action_row_path
        move.b  ROW_TYPE(a2),d0
file_resolve_path:
        move.w  d0,-(sp)
        bsr     association_resolve
        move.w  (sp)+,d0
        cmpi.b  #TYPE_EXEC,d0
        bne.s   .done
        lea     ACTION_PATH(a6),a0
        bsr.s   parameters_find
        bne.s   .done
        tst.b   PARAM_AUTO(a1)
        beq.s   .done
        move.b  #FILE_SAVED,FILE_DEFAULT(a6)
.done:
        rts

;------------------------------------------------------------------------------
; parameters_find
; Input: A0 counted full path, A6 state. Output: Z set and A1 matching
; record, or Z clear and A1 just past the populated records. Modifies
; D0-D3, A0-A1 and CCR. Use the browser's case-insensitive name comparison.
;------------------------------------------------------------------------------
parameters_find:
        movem.l d4/a2-a3,-(sp)
        movea.l a0,a3
        lea     PARAM_TABLE(a6),a2
        move.w  PARAM_COUNT(a6),d4
        bra.s   .test
.next:
        movea.l a3,a0
        movea.l a2,a1
        bsr     counted_name_equal
        tst.l   d0
        beq.s   .done
        adda.w  #PARAM_SIZE,a2
.test:
        dbra    d4,.next
        moveq   #1,d0
.done:
        movea.l a2,a1
        movem.l (sp)+,d4/a2-a3
        rts

;------------------------------------------------------------------------------
; parameters_begin
; Input: A6 ACTION_PATH. Output: draft flags and selected argument text
; with cursor at the start. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
parameters_begin:
        clr.l   PARAM_REMEMBER(a6)
        clr.w   EDIT_NAME(a6)
        clr.w   EDIT_CURSOR(a6)
        lea     ACTION_PATH(a6),a0
        bsr.s   parameters_find
        bne.s   .done
        st      PARAM_EXISTED(a6)
        move.b  #1,PARAM_REMEMBER(a6)
        move.b  PARAM_AUTO(a1),PARAM_DOUBLE(a6)
        lea     PARAM_ARGS(a1),a0
        tst.w   (a0)
        beq.s   .done
        st      PARAM_SELECTED(a6)
        lea     EDIT_NAME(a6),a1
        bra     transfer_copy_path
.done:
        rts

;------------------------------------------------------------------------------
; parameters_apply
; Input: A6 draft, CONFIG_TARGET and latest preferences under config_update's
; exclusive lock. Output: D0.L status, updated table. Modifies D0-D3,
; A0-A1 and CCR. Fill a removed slot with the last record. Order is private.
;------------------------------------------------------------------------------
parameters_apply:
        ; Accept only paths the settings decoder can read back.
        lea     CONFIG_TARGET(a6),a0
        bsr     clipboard_validate
        tst.l   d0
        bmi.s   .return
        lea     CONFIG_TARGET(a6),a0
        bsr     parameters_find
        beq.s   .existing
        tst.b   PARAM_REMEMBER(a6)
        beq.s   .done
        cmpi.w  #PARAM_SLOTS,PARAM_COUNT(a6)
        bhs.s   .full
        addq.w  #1,PARAM_COUNT(a6)
        move.l  a1,-(sp)
        lea     CONFIG_TARGET(a6),a0
        bsr     transfer_copy_path
        movea.l (sp)+,a1
        bra.s   .save
.existing:
        tst.b   PARAM_REMEMBER(a6)
        bne.s   .save
        subq.w  #1,PARAM_COUNT(a6)
        move.w  PARAM_COUNT(a6),d0
        mulu    #PARAM_SIZE,d0
        lea     PARAM_TABLE(a6),a0
        adda.w  d0,a0
        move.w  #PARAM_SIZE,d0
        bsr     bytes_copy
        bra.s   .done
.save:
        move.b  PARAM_DOUBLE(a6),PARAM_AUTO(a1)
        lea     PARAM_ARGS(a1),a1
        lea     EDIT_NAME(a6),a0
        bsr     transfer_copy_path
.done:
        moveq   #0,d0
        rts
.full:
        moveq   #ERR_ORNG,d0
.return:
        rts

;------------------------------------------------------------------------------
; fileinfo_open / fileinfo_call
; Input: A6 ACTION_PATH, D3.L key for Call (0 checks eligibility, -1 runs
; with the best available facilities). On check, D1.L is the local match.
; Output: Call returns D0.L status. A successful check with no local rule
; and a specific extension sets FILE_DEFAULT. Properties never probes.
; Open reports launch failures except Escape. Modifies D0-D3, A0-A1 and CCR.
; FileInfo II 3.50 section 12.6. Release every successful use, discarding
; borrowed pointers before returning. Never redirect the browser console.
;------------------------------------------------------------------------------
fileinfo_open:
        moveq   #-1,d3
        bsr.s   fileinfo_call
        cmpi.l  #ERR_NC,d0
        bne     file_launch_result
        rts

fileinfo_call:
        movem.l d4-d5/a2-a4,-(sp)
        move.l  d1,d5
        move.l  d3,d4
        lea     fileinfo_name(pc),a0
        moveq   #JOB_CURRENT,d1
        move.l  #'VECT',d2
        moveq   #0,d3
        moveq   #SMS_UTHG,d0
        bsr     thing_call
        tst.l   d0
        bne.s   .done
        lea     ACTION_PATH(a6),a0
        moveq   #-1,d1
        move.l  d4,d3
        lea     TH_CODE(a1),a4
        move.l  #'CALL',d0
        jsr     (a4)
        or.l    d4,d5                         ; launch or local rule
        bne.s   .free
        tst.l   d0
        bne.s   .free
        bsr.s   fileinfo_exact
        moveq   #0,d0                         ; wildcard still usable by menu
.free:
        move.l  d0,d4
        lea     fileinfo_name(pc),a0
        moveq   #JOB_CURRENT,d1
        moveq   #SMS_FTHG,d0
        bsr     thing_call
        move.l  d4,d0
.done:
        movem.l (sp)+,d4-d5/a2-a4
        rts

;------------------------------------------------------------------------------
; fileinfo_exact
; Input: A4 acquired VECT, A6 eligible file with no local rule. Output:
; select FileInfo II for double-click only for an explicit extension.
; Modifies D0-D3, A0-A3 and CCR. CALL includes the joker. SCAN with D2=0
; excludes it and allocates no action array. Pack 1..4 bytes from the
; leaf only, lower case and right justified as required by SCAN.
;------------------------------------------------------------------------------
fileinfo_exact:
        lea     SELECT_NAME(a6),a0
        move.w  (a0)+,d2
        adda.w  d2,a0
        moveq   #0,d1
        moveq   #0,d3
.next:
        subq.w  #1,d2
        bmi.s   .done
        moveq   #0,d0
        move.b  -(a0),d0
        cmpi.b  #'_',d0
        beq.s   .scan
        cmpi.b  #'.',d0
        beq.s   .scan
        cmpi.b  #'*',d0
        beq.s   .done
        cmpi.w  #32,d3
        beq.s   .done
        bsr     name_fold
        lsl.l   d3,d0
        or.l    d0,d1
        addq.w  #8,d3
        bra.s   .next
.scan:
        tst.l   d1
        beq.s   .done
        moveq   #0,d2
        move.l  #'SCAN',d0
        jsr     (a4)
        tst.l   d0
        bne.s   .done
        tst.w   d2
        beq.s   .done
        move.b  #FILE_FI2,FILE_DEFAULT(a6)
.done:
        rts

fileinfo_name:  dc.w    22
                dc.b    'FileInfo II extensions'
fileinfo_label: dc.w    21
                dc.b    'Open with FileInfo II',0
