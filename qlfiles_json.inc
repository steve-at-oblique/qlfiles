;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_json.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Reads and writes the preferences object. The JSON string codec adapts QL
; Studio's use of ASCII escapes to preserve native QL filename bytes.
;==============================================================================

;------------------------------------------------------------------------------
; json_decode
; Input: A0 first byte, A1 exclusive end, A6 state with empty preferences.
; Output: D0.L status and decoded preferences on success. Modifies D0-D3,
; A0-A1 and CCR. A5 holds the decoder's frame so a malformed token can
; unwind directly. The caller discards all decoded state after an error.
;------------------------------------------------------------------------------
json_decode:
        movem.l d4-d7/a2-a5,-(sp)
        movea.l sp,a5
        movea.l a1,a4
        moveq   #0,d6                           ; top-level member presence
        bsr     json_read_object
        cmpi.b  #'}',d0
        beq     .finish
.member:
        lea     json_fields(pc),a2
        moveq   #10,d5
        bsr     json_key
        bset    d0,d6
        bne     json_bad
        move.w  d0,d4
        cmpi.w  #5,d4
        bhs.s   .list
        bsr     json_number
        add.w   d4,d4
        lea     PREF_RECT(a6),a1                ; width, height, x, y, sidebar
        move.w  d0,(a1,d4.w)
        cmpi.w  #RECT_X,d4
        bne.s   .y
        bset    #0,PREF_ORIGIN(a6)
.y:
        cmpi.w  #RECT_Y,d4
        bne.s   .next
        bset    #1,PREF_ORIGIN(a6)
        bra.s   .next
.list:
        cmpi.w  #9,d4
        bne.s   .parameters
        bsr     json_space_unit
        bra.s   .next
.parameters:
        cmpi.w  #8,d4
        bne.s   .favorites
        bsr     json_parameters
        bra.s   .next
.favorites:
        cmpi.w  #5,d4
        bne.s   .hidden
        bsr     json_favorites
        bra.s   .next
.hidden:
        cmpi.w  #7,d4
        bne.s   .devices
        bsr     json_associations
        bra.s   .next
.devices:
        bsr     json_hidden
.next:
        moveq   #'}',d1
        bsr     json_separator
        cmpi.b  #',',d0
        beq     .member
.finish:
        bsr     json_space
        cmpa.l  a4,a0
        bne.s   json_bad
        moveq   #0,d0
        bra.s   json_result

;------------------------------------------------------------------------------
; json_bad / json_unsupported
; Input: decoder frame in A5. Output: returns from json_decode with bad-file
; or unsupported-field status. Restores the decoder's saved registers.
;------------------------------------------------------------------------------
json_unsupported:
        moveq   #ERR_NIMP,d0
        bra.s   json_result
json_bad:
        moveq   #ERR_FERR,d0
json_result:
        movea.l a5,sp
        movem.l (sp)+,d4-d7/a2-a5
        rts

;------------------------------------------------------------------------------
; json_space_unit
; Input: A0 value cursor, A4 end, A5 decoder frame, A6 state. Output:
; SPACE_UNIT set, A0 after the string. Modifies D0-D4, A0-A2, TEXT_BUFFER
; and CCR. Unknown values abort decoding like other unsupported settings.
;------------------------------------------------------------------------------
json_space_unit:
        lea     TEXT_BUFFER(a6),a2
        moveq   #7,d4                          ; longest name is "sectors"
        bsr     json_string
        move.l  a0,-(sp)
        moveq   #SPACE_AUTO,d4
.try:
        move.w  d4,d0
        bsr     space_unit_name
        lea     TEXT_BUFFER(a6),a1
        bsr     counted_name_equal
        tst.l   d0
        beq.s   .found
        dbra    d4,.try
        bra     json_bad
.found:
        move.b  d4,SPACE_UNIT(a6)
        movea.l (sp)+,a0
        rts

;------------------------------------------------------------------------------
; json_favorites / json_hidden
; Input: JSON cursor at an array value, A4 end, A5 decoder frame, A6 state.
; Output: advances the cursor and decodes the bounded list. Modifies D0-D5,
; D7, A0-A3 and CCR. Invalid or oversized data aborts the decoder.
;------------------------------------------------------------------------------
json_favorites:
        bsr     json_read_array
        cmpi.b  #']',d0
        beq     .done
.entry:
        move.w  FAVORITE_COUNT(a6),d0
        cmpi.w  #FAVORITE_MAX,d0
        bhs     json_bad
        move.l  a0,-(sp)
        bsr     favorite_at
        movea.l a0,a3
        movea.l (sp)+,a0
        moveq   #0,d7
        moveq   #'{',d0
        bsr     json_mark
.field:
        lea     json_fav_fields(pc),a2
        moveq   #2,d5
        bsr     json_key
        bset    d0,d7
        bne     json_bad
        movea.l a3,a2
        moveq   #NAME_MAX,d4
        tst.w   d0
        beq.s   .string
        lea     FAVORITE_PATH(a3),a2
        moveq   #PATH_MAX,d4
.string:
        bsr     json_string
        moveq   #'}',d1
        bsr     json_separator
        cmpi.b  #',',d0
        beq.s   .field
        cmpi.w  #3,d7
        bne     json_bad
        move.l  a0,-(sp)
        lea     FAVORITE_PATH(a3),a0
        bsr     navigation_prefix
        tst.w   d0
        beq     json_bad
        move.w  (a0),d1
        sub.w   d0,d1
        cmpi.w  #NAME_MAX+1,d1
        bhi     json_bad
        move.w  (a0),d0
        cmpi.b  #'_',1(a0,d0.w)
        bne     json_bad
        bsr     favorite_find
        cmp.w   FAVORITE_COUNT(a6),d0
        bne     json_bad
        movea.l (sp)+,a0
        addq.w  #1,FAVORITE_COUNT(a6)
        moveq   #']',d1
        bsr     json_separator
        cmpi.b  #',',d0
        beq     .entry
.done:
        rts

json_hidden:
        bsr     json_read_array
        cmpi.b  #']',d0
        beq.s   .done
.entry:
        move.w  HIDDEN_COUNT(a6),d0
        cmpi.w  #HIDDEN_MAX,d0
        bhs     json_bad
        mulu    #HIDDEN_SIZE,d0
        lea     HIDDEN_DEVICES(a6),a2
        adda.l  d0,a2
        moveq   #HIDDEN_SIZE-2,d4
        bsr     json_string
        move.l  a0,-(sp)
        movea.l a2,a0
        bsr     navigation_prefix
        cmp.w   (a2),d0
        bne     json_bad
        subq.w  #3,d0
        lea     2(a2),a1
.uppercase:
        andi.b  #$df,(a1)+
        dbra    d0,.uppercase
        movea.l a2,a0
        bsr     sidebar_hidden
        move.l  a0,d0
        bne     json_bad
        movea.l (sp)+,a0
        addq.w  #1,HIDDEN_COUNT(a6)
        moveq   #']',d1
        bsr     json_separator
        cmpi.b  #',',d0
        beq.s   .entry
.done:
        rts

;------------------------------------------------------------------------------
; json_key
; Input: A0 cursor, A2 table of offsets to zero-terminated keys (relative
; to json_keys), D5.W number of keys, A4 end, A5 frame, A6 state.
; Output: D0.W key index, cursor after colon. Modifies D0-D5, A0-A2, CCR.
; Unknown keys abort without allowing this version to replace the document.
;------------------------------------------------------------------------------
json_key:
        move.l  a2,-(sp)
        lea     TEXT_BUFFER(a6),a2
        moveq   #24,d4
        bsr     json_string
        movea.l (sp)+,a2
        moveq   #0,d4
.try:
        lea     json_keys(pc),a1
        adda.w  (a2)+,a1
        lea     TEXT_BUFFER+2(a6),a0
        move.w  TEXT_BUFFER(a6),d3
        subq.w  #1,d3
.match:
        cmpm.b  (a0)+,(a1)+
        bne.s   .advance
        dbra    d3,.match
        tst.b   (a1)
        beq.s   .found
.advance:
        addq.w  #1,d4
        cmp.w   d5,d4
        blo.s   .try
        bra     json_unsupported
.found:
        ; json_string's cursor was saved in D2 while comparing the key.
        movea.l d2,a0
        moveq   #':',d0
        bsr.s   json_mark
        move.w  d4,d0
        rts

;------------------------------------------------------------------------------
; json_read_object / json_read_array / json_separator / json_mark
; Input: A0 cursor, A4 end, A5 frame. Separator takes D1.B closing token.
; Mark takes D0.B expected token. Output: D0.B token and advanced cursor.
; Opening a container consumes its closing token only if empty. Modifies
; D0-D1, A0 and CCR. A misplaced delimiter aborts the decoder.
;------------------------------------------------------------------------------
json_read_object:
        moveq   #'{',d0
        moveq   #'}',d1
        bra.s   json_container
json_read_array:
        moveq   #'[',d0
        moveq   #']',d1
json_container:
        bsr.s   json_mark
        bsr.s   json_peek
        cmp.b   d1,d0
        bne.s   .done
        addq.l  #1,a0
.done:
        rts
json_separator:
        bsr.s   json_space
        bsr.s   json_get
        cmp.b   d1,d0
        beq.s   .done
        cmpi.b  #',',d0
        bne     json_bad
.done:
        rts
json_mark:
        move.w  d0,-(sp)
        bsr.s   json_space
        bsr.s   json_get
        cmp.b   1(sp),d0
        addq.l  #2,sp
        bne     json_bad
        rts

;------------------------------------------------------------------------------
; json_space / json_get / json_peek
; Input: A0 cursor, A4 end, A5 frame. Output: space skips JSON whitespace,
; get reads and advances, peek reads after skipping whitespace. Modifies
; D0, A0 and CCR. Get and peek abort on end of input.
;------------------------------------------------------------------------------
json_space:
        bra.s   .check
.next:
        addq.l  #1,a0
.check:
        cmpa.l  a4,a0
        bhs.s   .done
        move.b  (a0),d0
        cmpi.b  #' ',d0
        beq.s   .next
        cmpi.b  #9,d0
        beq.s   .next
        cmpi.b  #10,d0
        beq.s   .next
        cmpi.b  #13,d0
        beq.s   .next
.done:
        rts
json_peek:
        bsr.s   json_space
        cmpa.l  a4,a0
        bhs     json_bad
        move.b  (a0),d0
        rts
json_get:
        cmpa.l  a4,a0
        bhs     json_bad
        move.b  (a0)+,d0
        rts

;------------------------------------------------------------------------------
; json_number
; Input: A0 cursor, A4 end, A5 frame. Output: D0.W integer 0..32767, A0 after
; digits. Modifies D0-D3, A0 and CCR. Rejects out of range and leading zeros.
;------------------------------------------------------------------------------
json_number:
        bsr.s   json_space
        moveq   #0,d1
        moveq   #0,d3
        bsr.s   json_get
.digit:
        moveq   #0,d2
        move.b  d0,d2
        subi.w  #'0',d2
        cmpi.w  #9,d2
        bhi     json_bad
        tst.w   d1
        bne.s   .accumulate
        tst.b   d3
        bne     json_bad
.accumulate:
        st      d3
        mulu    #10,d1
        add.l   d2,d1
        cmpi.l  #32767,d1
        bhi     json_bad
        cmpa.l  a4,a0
        bhs.s   .done
        move.b  (a0),d0
        cmpi.b  #'0',d0
        blo.s   .done
        cmpi.b  #'9',d0
        bhi.s   .done
        addq.l  #1,a0
        bra.s   .digit
.done:
        move.l  d1,d0
        rts

;------------------------------------------------------------------------------
; json_string / json_hex_digit
; Input: A0 cursor, A4 end, A5 frame. String takes A2 counted destination,
; D4.W capacity. Output: counted nonempty native byte string, D2.L cursor
; after end quote. Hex returns D0.B nibble. Modifies D0-D3, A0 and CCR.
;------------------------------------------------------------------------------
json_string:
        bsr.s   json_value_string
        tst.w   d3
        beq     json_bad
        rts

; Same contract as json_string, allowing an empty argument string.
json_value_string:
        moveq   #'"',d0
        bsr     json_mark
        moveq   #0,d3
.byte:
        bsr     json_get
        cmpi.b  #'"',d0
        beq.s   .done
        cmpi.b  #92,d0
        beq.s   .escape
        cmpi.b  #126,d0
        bhi     json_bad
        cmpi.b  #' ',d0
        blo     json_bad
.store:
        cmp.w   d4,d3
        bhs     json_bad
        move.b  d0,2(a2,d3.w)
        addq.w  #1,d3
        bra.s   .byte
.escape:
        bsr     json_get
        cmpi.b  #'"',d0
        beq.s   .store
        cmpi.b  #92,d0
        beq.s   .store
        cmpi.b  #'/',d0
        beq.s   .store
        cmpi.b  #'u',d0
        bne     json_bad
        bsr     json_get
        cmpi.b  #'0',d0
        bne     json_bad
        bsr     json_get
        cmpi.b  #'0',d0
        bne     json_bad
        bsr.s   json_hex_digit
        lsl.b   #4,d0
        move.b  d0,d1
        bsr.s   json_hex_digit
        or.b    d1,d0
        beq     json_bad
        bra.s   .store
.done:
        move.w  d3,(a2)
        move.l  a0,d2
        rts

json_hex_digit:
        bsr     json_get
        subi.b  #'0',d0
        cmpi.b  #9,d0
        bls.s   .done
        addi.b  #'0',d0
        andi.b  #$df,d0
        subi.b  #'A',d0
        cmpi.b  #5,d0
        bhi     json_bad
        addi.b  #10,d0
.done:
        rts

json_fields:
        dc.w    .width-json_keys,.height-json_keys,.x-json_keys,.y-json_keys
        dc.w    .sidebar-json_keys,.favorites-json_keys,.hidden-json_keys
        dc.w    .associations-json_keys,.parameters-json_keys,.space-json_keys
.width: dc.b    'width',0
.height: dc.b   'height',0
.x:     dc.b    'x',0
.y:     dc.b    'y',0
.sidebar: dc.b  'sidebarWidth',0
.favorites: dc.b 'favorites',0
.hidden: dc.b   'hiddenDevices',0
.associations: dc.b 'associations',0
.parameters: dc.b 'parameters',0
.space: dc.b    'spaceUnit',0
        even
json_fav_fields:
        dc.w    .name-json_keys,.path-json_keys
.name:  dc.b    'name',0
.path:  dc.b    'path',0
        even
json_keys       equ     json_fields

;------------------------------------------------------------------------------
; json_encode
; Input: A0 buffer with CONFIG_CAP bytes, A6 preferences. Output: A0 byte
; after the document. Modifies D0-D3, A0-A1 and CCR. Config limits guarantee
; capacity even if each counted string byte needs a six-character escape.
; Unset geometry fields are omitted so they keep their display defaults.
;------------------------------------------------------------------------------
json_encode:
        movem.l d4-d6/a2-a3,-(sp)
        move.b  #'{',(a0)+
        move.b  #10,(a0)+
        lea     json_number_labels(pc),a3
        moveq   #0,d4
.number:
        move.w  (a3)+,d0
        lea     json_number_labels(pc),a2
        adda.w  d0,a2
        lea     PREF_RECT(a6),a1
        moveq   #0,d0
        move.w  (a1,d4.w),d0
        cmpi.w  #RECT_X,d4
        beq.s   .has_x
        cmpi.w  #RECT_Y,d4
        beq.s   .has_y
        tst.w   d0
        bra.s   .number_present
.has_x:
        btst    #0,PREF_ORIGIN(a6)
        bra.s   .number_present
.has_y:
        btst    #1,PREF_ORIGIN(a6)
.number_present:
        beq.s   .next_number
        move.l  d0,-(sp)
        bsr     json_literal
        move.l  (sp)+,d0
        movea.l a0,a1
        bsr     format_uint
        movea.l a1,a0
        move.b  #',',(a0)+
        move.b  #10,(a0)+
.next_number:
        addq.w  #2,d4
        cmpi.w  #RECT_SIZE+2,d4
        blo.s   .number

        lea     json_space_label(pc),a2
        bsr     json_literal
        movea.l a0,a3
        moveq   #0,d0
        move.b  SPACE_UNIT(a6),d0
        bsr     space_unit_name
        movea.l a0,a2
        movea.l a3,a0
        bsr     json_encode_string
        lea     json_favorites_start(pc),a2
        bsr     json_literal
        lea     FAVORITES(a6),a3
        move.w  FAVORITE_COUNT(a6),d5
        beq.s   .hidden_start
.favorite:
        lea     json_name_label(pc),a2
        bsr     json_literal
        movea.l a3,a2
        bsr     json_encode_string
        lea     json_path_label(pc),a2
        bsr     json_literal
        lea     FAVORITE_PATH(a3),a2
        bsr     json_encode_string
        adda.w  #FAVORITE_SIZE,a3
        move.b  #'}',(a0)+
        subq.w  #1,d5
        beq.s   .last_favorite
        move.b  #',',(a0)+
        bra.s   .favorite
.last_favorite:
        move.b  #10,(a0)+
        move.b  #' ',(a0)+
        move.b  #' ',(a0)+

.hidden_start:
        lea     json_hidden_start(pc),a2
        bsr     json_literal
        lea     HIDDEN_DEVICES(a6),a3
        move.w  HIDDEN_COUNT(a6),d5
        beq.s   .finish
.hidden:
        movea.l a3,a2
        bsr.s   json_encode_string
        addq.l  #HIDDEN_SIZE,a3
        subq.w  #1,d5
        beq.s   .finish
        move.b  #',',(a0)+
        move.b  #' ',(a0)+
        bra.s   .hidden
.finish:
        tst.w   RULE_COUNT(a6)
        beq.s   .parameters
        bsr     json_write_associations
.parameters:
        tst.w   PARAM_COUNT(a6)
        beq.s   .end
        bsr     json_write_parameters
.end:
        lea     json_end(pc),a2
        bsr.s   json_literal
        movem.l (sp)+,d4-d6/a2-a3
        rts

;------------------------------------------------------------------------------
; json_encode_string / json_literal
; Input: A0 output cursor, A2 counted string or zero-terminated literal.
; Output: A0 advanced. Modifies D0-D3, A0, A2 and CCR. Quotes and backslash
; use short escapes, non-ASCII bytes use the original QL byte as \u00XX.
;------------------------------------------------------------------------------
json_encode_string:
        move.b  #'"',(a0)+
        move.w  (a2)+,d3
        bra.s   .test
.next:
        moveq   #0,d0
        move.b  (a2)+,d0
        cmpi.b  #'"',d0
        beq.s   .escape
        cmpi.b  #92,d0
        beq.s   .escape
        cmpi.b  #' ',d0
        blo.s   .unicode
        cmpi.b  #126,d0
        bls.s   .plain
.unicode:
        move.b  #92,(a0)+
        move.b  #'u',(a0)+
        move.b  #'0',(a0)+
        move.b  #'0',(a0)+
        move.w  d0,d1
        lsr.w   #4,d1
        andi.w  #$f,d0
        move.l  a2,-(sp)
        lea     json_hex_chars(pc),a2
        move.b  (a2,d1.w),(a0)+
        move.b  (a2,d0.w),(a0)+
        movea.l (sp)+,a2
        bra.s   .test
.escape:
        move.b  #92,(a0)+
.plain:
        move.b  d0,(a0)+
.test:
        dbra    d3,.next
        move.b  #'"',(a0)+
        rts
json_literal:
        move.b  (a2)+,d0
        beq.s   .done
        move.b  d0,(a0)+
        bra.s   json_literal
.done:
        rts

json_hex_chars:
        dc.b    '0123456789abcdef'
json_number_labels:
        dc.w    .width-json_number_labels,.height-json_number_labels
        dc.w    .x-json_number_labels,.y-json_number_labels,.side-json_number_labels
.width: dc.b    '  "width": ',0
.height: dc.b   '  "height": ',0
.x:     dc.b    '  "x": ',0
.y:     dc.b    '  "y": ',0
.side:  dc.b    '  "sidebarWidth": ',0
json_space_label:
        dc.b    '  "spaceUnit": ',0
json_favorites_start:
        dc.b    ',',10,'  "favorites": [',0
json_name_label:
        dc.b    10,'    {"name": ',0
json_path_label:
        dc.b    ', "path": ',0
json_hidden_start:
        dc.b    '],',10,'  "hiddenDevices": [',0
json_end:
        dc.b    ']',10,'}',10,0
        even

;------------------------------------------------------------------------------
; json_associations
; Input: A0 array cursor, A4 end, A5 decoder frame, A6 state. Output: decoded
; rules and advanced A0. Modifies D0-D5, D7, A0-A3 and CCR. Optional fields
; are omitted when empty. Reject duplicate keys before publishing each rule.
;------------------------------------------------------------------------------
json_associations:
        bsr     json_read_array
        cmpi.b  #']',d0
        beq     .done
.entry:
        move.w  RULE_COUNT(a6),d0
        cmpi.w  #RULE_MAX,d0
        bhs     json_bad
        move.l  a0,-(sp)
        bsr     association_at
        bsr     association_clear
        movea.l a0,a3
        movea.l (sp)+,a0
        moveq   #0,d7
        moveq   #'{',d0
        bsr     json_mark
.field:
        lea     json_rule_fields(pc),a2
        moveq   #6,d5
        bsr     json_key
        bset    d0,d7
        bne     json_bad
        cmpi.w  #5,d0
        beq.s   .action
        bsr     association_field
        bsr     json_string
        bsr     json_check_edit
        bra.s   .next
.action:
        lea     TEXT_BUFFER(a6),a2
        moveq   #4,d4
        bsr     json_string
        move.l  a0,-(sp)
        moveq   #0,d4
.try:
        move.w  d4,d0
        bsr     association_action_name
        lea     TEXT_BUFFER(a6),a0
        bsr     counted_name_equal
        tst.l   d0
        beq.s   .found
        addq.w  #1,d4
        cmpi.w  #FILE_ASK,d4
        bls.s   .try
        bra     json_bad
.found:
        move.w  d4,RULE_ACTION(a3)
        movea.l (sp)+,a0
.next:
        moveq   #'}',d1
        bsr     json_separator
        cmpi.b  #',',d0
        beq     .field
        move.l  a0,-(sp)
        movea.l a3,a0
        bsr     association_validate
        tst.l   d0
        bne     json_bad
        movea.l a3,a0
        bsr     association_find
        cmp.w   RULE_COUNT(a6),d0
        bne     json_bad
        addq.w  #1,RULE_COUNT(a6)
        movea.l (sp)+,a0
        moveq   #']',d1
        bsr     json_separator
        cmpi.b  #',',d0
        beq     .entry
.done:
        rts

;------------------------------------------------------------------------------
; json_write_associations
; Input: A0 output cursor after hidden items, A6 preferences with rules.
; Output: A0 after the final object. Modifies D0-D6, A0-A3 and CCR. json_end
; closes the array. Field order matches the application editor.
;------------------------------------------------------------------------------
json_write_associations:
        lea     .start(pc),a2
        bsr     json_literal
        lea     RULES(a6),a3
        move.w  RULE_COUNT(a6),d6
.entry:
        lea     .object(pc),a2
        bsr     json_literal
        moveq   #0,d5
.field:
        move.w  d5,d0
        bsr     association_field
        tst.w   (a2)
        beq.s   .next
        tst.w   d5
        beq.s   .write
        move.b  #',',(a0)+
        move.b  #' ',(a0)+
.write:
        bsr.s   .pair
.next:
        addq.w  #1,d5
        cmpi.w  #5,d5
        blo.s   .field
        move.b  #',',(a0)+
        move.b  #' ',(a0)+
        move.w  RULE_ACTION(a3),d0
        bsr     association_action_name
        movea.l a1,a2
        bsr.s   .pair
        move.b  #'}',(a0)+
        subq.w  #1,d6
        beq.s   .done
        move.b  #',',(a0)+
        adda.w  #RULE_SIZE,a3
        bra.s   .entry
.done:
        move.b  #10,(a0)+
        move.b  #' ',(a0)+
        move.b  #' ',(a0)+
        rts
; D5.W key index, A2 string. Emit one key/value pair at A0.
.pair:
        move.l  a2,-(sp)
        move.w  d5,d0
        add.w   d0,d0
        lea     json_rule_fields(pc),a1
        lea     json_keys(pc),a2
        adda.w  (a1,d0.w),a2
        move.b  #'"',(a0)+
        bsr     json_literal
        move.b  #'"',(a0)+
        move.b  #':',(a0)+
        move.b  #' ',(a0)+
        movea.l (sp)+,a2
        bra     json_encode_string
.start: dc.b    '],',10,'  "associations": [',0
.object: dc.b   10,'    {',0
        even
json_rule_fields:
        dc.w    .key-json_keys,.viewer-json_keys,.vargs-json_keys
        dc.w    .editor-json_keys,.eargs-json_keys,.action-json_keys
.key:   dc.b    'match',0
.viewer: dc.b   'viewer',0
.vargs: dc.b    'viewArgs',0
.editor: dc.b   'editor',0
.eargs: dc.b    'editArgs',0
.action: dc.b   'default',0
        even

;------------------------------------------------------------------------------
; json_check_edit
; Input: A2 counted string, A5 decoder frame. Reject control characters
; before direct display in an editor. Modifies D0-D1, A2 and CCR.
;------------------------------------------------------------------------------
json_check_edit:
        move.w  (a2)+,d1
        bra.s   .count
.check:
        move.b  (a2)+,d0
        cmpi.b  #' ',d0
        blo     json_bad
        cmpi.b  #127,d0
        beq     json_bad
.count:
        dbra    d1,.check
        rts

;------------------------------------------------------------------------------
; json_parameters
; Input: A0 array cursor, A4 end, A5 decoder frame, A6 state. Output: A0
; advanced and validated per-program preferences. Modifies D0-D5, D7,
; A0-A3 and CCR. Require path and args. Missing doubleClick means off.
;------------------------------------------------------------------------------
json_parameters:
        bsr     json_read_array
        cmpi.b  #']',d0
        beq     .done
.entry:
        move.w  PARAM_COUNT(a6),d0
        cmpi.w  #PARAM_SLOTS,d0
        bhs     json_bad
        mulu    #PARAM_SIZE,d0
        lea     PARAM_TABLE(a6),a3
        adda.w  d0,a3
        clr.b   PARAM_AUTO(a3)
        moveq   #0,d7
        moveq   #'{',d0
        bsr     json_mark
.field:
        lea     .fields(pc),a2
        moveq   #3,d5
        bsr     json_key
        bset    d0,d7
        bne     json_bad
        tst.w   d0
        bne.s   .args
        movea.l a3,a2
        moveq   #PATH_MAX,d4
        bsr     json_string
        bra.s   .next
.args:
        cmpi.w  #1,d0
        bne.s   .auto
        lea     PARAM_ARGS(a3),a2
        moveq   #PARAM_MAX,d4
        bsr     json_value_string
        bsr     json_check_edit
        bra.s   .next
.auto:
        bsr     json_number
        cmpi.w  #1,d0
        bhi     json_bad
        move.b  d0,PARAM_AUTO(a3)
.next:
        moveq   #'}',d1
        bsr     json_separator
        cmpi.b  #',',d0
        beq     .field
        andi.w  #3,d7
        cmpi.w  #3,d7
        bne     json_bad
        move.l  a0,-(sp)
        movea.l a3,a0
        bsr     clipboard_validate
        tst.l   d0
        bmi     json_bad
        movea.l a3,a0
        bsr     parameters_find
        beq     json_bad
        movea.l (sp)+,a0
        addq.w  #1,PARAM_COUNT(a6)
        moveq   #']',d1
        bsr     json_separator
        cmpi.b  #',',d0
        beq     .entry
.done:
        rts
.fields:
        dc.w    .path-json_keys,.arguments-json_keys,.click-json_keys
.path:  dc.b    'path',0
.arguments: dc.b 'args',0
.click: dc.b    'doubleClick',0
        even

;------------------------------------------------------------------------------
; json_write_parameters
; Input: A0 cursor after previous array items, A6 nonempty parameter table.
; Output: A0 past last object for json_end. Modifies D0-D3, D5, A0-A3 and CCR.
;------------------------------------------------------------------------------
json_write_parameters:
        lea     .start(pc),a2
        bsr     json_literal
        lea     PARAM_TABLE(a6),a3
        move.w  PARAM_COUNT(a6),d5
.entry:
        lea     .path(pc),a2
        bsr     json_literal
        movea.l a3,a2
        bsr     json_encode_string
        lea     .args(pc),a2
        bsr     json_literal
        lea     PARAM_ARGS(a3),a2
        bsr     json_encode_string
        lea     .click(pc),a2
        bsr     json_literal
        moveq   #'0',d0
        add.b   PARAM_AUTO(a3),d0
        move.b  d0,(a0)+
        move.b  #'}',(a0)+
        subq.w  #1,d5
        beq.s   .done
        move.b  #',',(a0)+
        adda.w  #PARAM_SIZE,a3
        bra.s   .entry
.done:
        move.b  #10,(a0)+
        move.b  #' ',(a0)+
        move.b  #' ',(a0)+
        rts
.start: dc.b    '],',10,'  "parameters": [',0
.path:  dc.b    10,'    {"path": ',0
.args:  dc.b    ', "args": ',0
.click: dc.b    ', "doubleClick": ',0
        even
