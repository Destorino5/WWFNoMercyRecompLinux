"""Extend US Rev 1 data lookups used by the native roster and arena selectors."""
from pathlib import Path
import re
import sys

HEADER = """// AKI roster and venue extensions
extern int nm_venue_enabled(void);
extern void nm_roster_loaded(unsigned);
extern unsigned nm_venue_open(uint8_t*, unsigned, unsigned);
extern unsigned nm_venue_scroll(uint8_t*, unsigned, unsigned);
extern int nm_venue_turn(uint8_t*, unsigned, unsigned);
extern int nm_venue_moved(unsigned);
extern unsigned nm_venue_preview(uint8_t*);
extern unsigned nm_venue_label(uint8_t*, unsigned);
extern unsigned nm_venue_confirm(const uint8_t*, unsigned);
extern void nm_prompt_arena(uint8_t*, uint32_t);
extern unsigned nm_venue_decoration(uint8_t*, unsigned, unsigned*);
extern int nm_event_extra(unsigned);
extern unsigned nm_event_venue(unsigned);
extern unsigned nm_event_layout(unsigned);
extern uint32_t nm_event_name(uint8_t*, unsigned);
extern uint32_t nm_plate_layout(uint8_t*, uint32_t);
extern uint32_t nm_stage_tile(uint8_t*, uint32_t, uint32_t);
extern uint32_t nm_sting_bat(uint8_t*, uint32_t, uint32_t, uint32_t, uint32_t);
extern uint32_t nm_venue_vs(uint8_t*, uint32_t);
extern int nm_roster_type(unsigned, unsigned);
extern int nm_roster_pages(uint8_t*);
extern uint32_t nm_roster_list(uint8_t*);
extern uint32_t nm_roster_base(uint8_t*, uint32_t);
extern uint32_t nm_roster_cell(uint8_t*, uint32_t, uint32_t);
extern uint32_t nm_roster_index(uint32_t);
extern uint32_t nm_roster_id(uint32_t);
extern uint32_t nm_roster_record(uint8_t*, uint32_t, int);
extern uint32_t nm_roster_bio(uint8_t*, uint32_t, uint32_t);
extern uint32_t nm_roster_position(uint8_t*,uint32_t);
extern unsigned nm_roster_order(uint8_t*,unsigned,int);
extern unsigned nm_roster_step(uint8_t*,unsigned,int);
extern uint32_t nm_roster_random(uint8_t*, uint32_t);
extern uint32_t nm_roster_portrait(uint32_t, uint32_t, uint32_t);
"""


def patch(directory):
    units = {}
    def source(unit):
        if unit not in units:
            units[unit] = (directory/f"funcs_{unit}.c").read_text()
        return units[unit]

    def edit(unit, address, expected, replacement, copies=1):
        code = source(unit)
        marker = f"// 0x80{address}:"
        if code.count(marker) != copies:
            raise ValueError(f"Unexpected menu site {address}")
        lines = list(re.finditer(marker+r"[^\n]*\n", code))
        for match in reversed(lines):
            at = match.end()
            indent = re.match(r" +", code[at:])[0]
            original = indent+expected+"\n"
            changed = indent+replacement+"\n"
            if code.startswith(changed, at):
                continue
            if not code.startswith(original, at):
                raise ValueError(f"Unexpected instruction at {address}: {code[at:at+80]}")
            code = code[:at]+changed+code[at+len(original):]
        units[unit] = code

    def enter(unit, function, hook):
        code = source(unit)
        marker = f"RECOMP_FUNC void func_80{function}(uint8_t* rdram, recomp_context* ctx) {{\n"
        if code.count(marker)!=1:
            raise ValueError(f"Unexpected menu function {function}")
        if marker+hook not in code:
            units[unit] = code.replace(marker,marker+hook+"\n")

    # Release the VS snapshot at the real model, costume and substitution
    # writes, including a replacement by the same character in a Rumble.
    for pc,reg in [("014150",13),("014244",19),("015C2C",2)]:
        store=f"MEM_B(0X626C, ctx->r1) = ctx->r{reg};"
        edit(7,pc,store,store+"\n    nm_roster_loaded((uint32_t)ctx->r1 - 0x80070000u);")

    # The bidirectional ID lookup also feeds the actor preview and VS card.
    for function, query in {
        "00A7D8":"nm_roster_cell(rdram, ctx->r4, ctx->r5)",
        "00A6DC":"nm_roster_position(rdram,ctx->r4)",
        "00AE38":"nm_roster_id(ctx->r4)",
        "00AE78":"nm_roster_index(ctx->r4)",
        "00B4B8":"nm_roster_bio(rdram, ctx->r4, ctx->r5)",
        "00B560":"nm_roster_record(rdram, ctx->r4, 1)",
    }.items():
        enter(4,function,f"    uint32_t extra = {query};\n    if (extra) {{ ctx->r2 = S32(extra); return; }}")

    # Cartridge-default decoders index their own ROM-only pointer table.
    # Never pass an expansion ordinal into that table.
    for function,moves in [("00B834",0),("00B914",1)]:
        reg=5 if moves else 6
        lookup=("nm_roster_record(rdram, nm_roster_index(ctx->r4), 1)" if moves else
                "nm_roster_bio(rdram, nm_roster_index(ctx->r4), ctx->r5)")
        enter(5,function,f"""    if (nm_roster_index(ctx->r4)) {{
        uint32_t p = {lookup};
        if (p) for (unsigned i=0; i<{216 if moves else 78}; ++i)
            MEM_B(i,ctx->r{reg}) = MEM_B(i,(int64_t)S32(p));
        return;
    }}""")

    enter(59,"1370FC","    if (nm_roster_index(ctx->r4)) { ctx->r2 = 1; return; }")
    # The native free-costume search serves initial selection, cycling,
    # Random and duplicate checks. Leave old event loads alone.
    enter(51,"10A89C","    if (!nm_roster_type(ctx->r4,ctx->r5)) { ctx->r2=S32(-1); return; }")
    # All four types now use the game's ordinary duplicate and attire checks.
    edit(50,"1095B8","ctx->r19 = ADD32(0, 0XB);","ctx->r19 = nm_roster_pages(rdram) - 1;")
    for unit,pc,reg in [(50,"109600",2),(51,"10AA54",17),(51,"10C584",16),(52,"111018",2)]:
        edit(unit,pc,f"ctx->r2 = SIGNED(ctx->r{reg}) < 0XC ? 1 : 0;",
             f"ctx->r2 = SIGNED(ctx->r{reg}) < nm_roster_pages(rdram) ? 1 : 0;")

    # Preserve physical page numbers. Rotate through the same order in
    # both directions and in the native jump list, including blank skips.
    for unit,pc,reg,sign,copies in [(50,"1095D0",2,"-",1),(50,"1095F0",2,"",1),
                                    (51,"10C580",16,"",1),(51,"10C59C",16,"",2)]:
        edit(unit,pc,f"ctx->r{reg} = ADD32(ctx->r{reg}, {sign}0X1);",
             f"ctx->r{reg} = nm_roster_step(rdram,ctx->r{reg},{sign}1);",copies)
    edit(59,"137A4C","ctx->r2 = ctx->r2 & 0X1F;",
         "ctx->r2 = nm_roster_order(rdram,ctx->r2 & 0X1F,1);")
    edit(59,"137A5C","ctx->r4 = ADD32(ctx->r16, 0);",
         "ctx->r4 = nm_roster_order(rdram,ctx->r16,0);",2)
    edit(59,"137A68","MEM_H(0X0, ctx->r19) = ctx->r16;",
         "MEM_H(0X0, ctx->r19) = nm_roster_order(rdram,ctx->r16,0);")

    # Random uses the same RNG draw and eligibility checks. Include new
    # records in its range without sampling locked or uninitialised rows.
    edit(51,"10AA34","// 0x8010AA38: subu        $a0, $v0, $a0\n    ctx->r4 = SUB32(ctx->r2, ctx->r4);",
        "// 0x8010AA38: subu        $a0, $v0, $a0\n    ctx->r4 = nm_roster_random(rdram, ctx->r2);")

    # Cursor rotation, backtracking, initial load and stable title rendering.
    for unit,pc,reg,off in [(50,"109638",3,2),(51,"10A5BC",3,2),(51,"10BBA4",3,2),
                            (52,"111088",2,3),(52,"111918",4,3),(59,"13733C",3,2),
                            (59,"137958",2,3),(55,"11F540",2,4),(55,"120FE4",5,3)]:
        title=unit==55
        edit(unit,pc,f"ctx->r{reg} = ADD32(ctx->r{reg}, -0X{'664A' if title else '6670'});",
             f"ctx->r{reg} = S32(nm_roster_base(rdram, ctx->r{off}){' + 38' if title else ''});")
    for unit,pc,reg in [(51,"10C684",2),(51,"10C6E4",2),(59,"13721C",2),
                        (59,"137274",2),(59,"1372B0",1)]:
        edit(unit,pc,f"ctx->r2 = MEM_HU(ctx->r{reg}, -0X664C);",
             f"{{ uint32_t off = (uint32_t)ctx->r{reg} - 0x800b0000u;\n"
             "      ctx->r2 = MEM_HU(36, (int64_t)S32(nm_roster_base(rdram, off) + off)); }")

    # The game's stable jump list has a separate twelve-entry scratch array.
    # Relocate its writer and all three readers together. The edit menu also
    # uses the old scratch address for unrelated data and keeps that address.
    edit(59,"137A78","ctx->r2 = SIGNED(ctx->r16) < 0XC ? 1 : 0;",
         "ctx->r2 = SIGNED(ctx->r16) < nm_roster_pages(rdram) ? 1 : 0;")
    for unit,pc,reg in [(59,"137A38",19),(55,"11F6BC",8)]:
        edit(unit,pc,f"ctx->r{reg} = ADD32(ctx->r{reg}, -0X4760);",
             f"ctx->r{reg} = S32(nm_roster_list(rdram));")
    for unit,pc,dst,src in [(59,"137930",2,1),(55,"11F844",21,21)]:
        edit(unit,pc,f"ctx->r{dst} = MEM_HU(ctx->r{src}, -0X4760);",
             f"ctx->r{dst} = MEM_HU((int32_t)ctx->r{src} - (int32_t)0x80160000u, "
             "(int64_t)S32(nm_roster_list(rdram)));")

    # Ordinals after 64 normally identify creations. Use the stock green
    # frame and profile strip for imports. Leave genuine CAWs red.
    for unit,pc,reg,n in [(53,"114584",2,1),(53,"114674",5,1),(55,"11E08C",2,2)]:
        edit(unit,pc,f"ctx->r{reg} = SIGNED(ctx->r2) < 0X41 ? 1 : 0;",
             f"ctx->r{reg} = SIGNED(ctx->r2) < 0X41 || nm_roster_id(ctx->r2);",n)

    # The general image cache validates the file number before the file
    # resolver runs. Keep all venue art in sync with the event catalogue.
    edit(39,"0DF2D8","ctx->r2 = ctx->r16 < 0X4C03 ? 1 : 0;",
         "extern int nm_venue_image(unsigned);\n"
         "    ctx->r2 = ctx->r16 < 0X4C03 || (ctx->r16 >= 0x7500 && ctx->r16 < 0x7580) || nm_venue_image(ctx->r16);")

    # The native portrait lookup returns a *signed byte* relative to 45B3.
    # Route to an independent image after that conversion, before the cache.
    # The last two lookups draw the results and Pay Per View card.
    for unit,call,pc,reg in [(53,"114DB4","114DC4",2),(53,"115170","11518C",2),
                             (53,"1153C4","1153E0",2),(54,"11A3E0","11A3F0",2),(55,"11DD3C","11DD4C",22),
                             (56,"123AE0","123AF0",23),(57,"12C2D8","12C2F0",5)]:
        code = source(unit)
        pos = code.index(f"// 0x80{call}:")
        at = code.index("    func_8000AB9C(rdram, ctx);",pos)
        if at-pos>220:
            raise ValueError("Unexpected portrait consumer")
        capture = f"    uint32_t portrait_{pc} = ctx->r4, attire_{pc} = ctx->r5;\n"
        if capture not in code:
            units[unit]=code[:at]+capture+code[at:]
        edit(unit,pc,f"ctx->r{reg} = ADD32(ctx->r2, 0X45B3);",
             f"ctx->r{reg} = nm_roster_portrait(portrait_{pc}, attire_{pc}, ADD32(ctx->r2, 0X45B3));")

    # Leave the original Arena objects, compaction, D-pad repeat, audio
    # and tabs intact. Scroll the visible labels before the cursor commits.
    edit(57,"12D700","MEM_H(-0X7684, ctx->r1) = ctx->r16;",
         "MEM_H(-0X7684, ctx->r1) = nm_venue_open(rdram, ctx->r16, ctx->r18);")
    # A successful list change participates in the game cursor path even
    # if the destination row number happens to equal the old one.
    enter(51,"10BE34","""    if ((uint32_t)ctx->r4 == 0x80158978u) {
        int row = nm_venue_turn(rdram,ctx->r4,ctx->r5);
        if (row >= 0) {
            // The brand is a separate action. It is legal even when
            // the native page still considers row zero uninitialised.
            recomp_context sound = *ctx;
            sound.r4 = 0x401;
            func_800173C0(rdram, &sound);
            ctx->r2 = row;
            return;
        }
    }""")
    edit(52,"111F88","ctx->r2 = MEM_H(ctx->r20, 0X4);",
         "int brand_changed = nm_venue_moved(ctx->r20); ctx->r2 = brand_changed ? -1 : MEM_H(ctx->r20, 0X4);")
    # Preserve the native row animation. A turn already sounded above.
    # Capacity scrolls still use the guest's regular cursor sound.
    edit(52,"111FDC","// 0x80111FE0: nop\n\n    func_800173C0(rdram, ctx);",
        "// 0x80111FE0: nop\n\n    if (brand_changed!=2) func_800173C0(rdram, ctx);")
    edit(51,"10BECC","ctx->r2 = MEM_H(ctx->r4, 0X4);",
         """if ((uint32_t)ctx->r4 == 0x80158978u) ctx->r16 = nm_venue_scroll(rdram, ctx->r4, ctx->r16);
    ctx->r2 = MEM_H(ctx->r4, 0X4);""")
    # Confirm and tab-navigation paths resolve the added venue before
    # the layout byte can ever reach a stock venue lookup.
    for unit,pc,n in [(51,"10D19C",2),(51,"10D288",1),(52,"10DF64",1),(52,"110A18",1),(52,"110A34",1)]:
        edit(unit,pc,"MEM_B(-0X6B91, ctx->r1) = ctx->r2;",
             "MEM_B(-0X6B91, ctx->r1) = nm_venue_confirm(rdram,ctx->r2);",n)
    # The tab also saves a layout for the next visit. The Nitro cursor
    # lives in the extension, so keep that byte within stock bounds.
    for pc,n in [("10E008",1),("110A84",2)]:
        edit(52,pc,"MEM_B(-0X7EAA, ctx->r1) = ctx->r2;",
             "MEM_B(-0X7EAA, ctx->r1) = nm_venue_confirm(rdram,ctx->r2);",n)
    # 650A is the composite preview. 650B is a row with its own label
    # and six preview tiles. Never index the ten-element stock arrays for it.
    edit(56,"1246F0","ctx->r3 = MEM_HU(ctx->r17, 0X60);",
         "uint32_t arenaRow = ctx->r17;\n    ctx->r3 = MEM_HU(ctx->r17, 0X60);")
    # Submit the brand and scrollbar through the native preview tile
    # renderer, retaining the same transform, opacity, scissor and timing.
    edit(56,"1247E8","// 0x801247EC: nop","""// 0x801247EC: nop
    for (unsigned decoration=0; decoration<3; ++decoration) {
        unsigned rect;
        unsigned id = nm_venue_decoration(rdram, decoration, &rect);
        if (!id) break;
        ctx->r4 = ADD32(ctx->r29, 0x30);
        ctx->r5 = id;
        func_800E06D8(rdram, ctx);
        if (decoration==0) nm_prompt_arena(rdram, (uint32_t)ctx->r2);
        ctx->r4 = ADD32(ctx->r29, 0x30);
        ctx->r5 = S32(rect);
        ctx->r6 = ctx->r2;
        ctx->r7 = ADD32(ctx->r29, 0x20);
        MEM_W(0x10,ctx->r29) = ADD32(ctx->r29, 0x28);
        MEM_W(0x14,ctx->r29) = 1;
        MEM_W(0x18,ctx->r29) = 0;
        func_8011C5D4(rdram, ctx);
        int64_t dl = MEM_W(ctx->r29, 0x30);
        MEM_W(0,dl) = 0x07000206;
        MEM_W(4,dl) = 0x00000604;
        MEM_W(0x30,ctx->r29) = ADD32(dl,8);
    }""")
    edit(56,"124874","ctx->r5 = MEM_HU(ctx->r5, -0X7FBC);",
         "ctx->r5 = ctx->r16 == 11 ? nm_venue_label(rdram,arenaRow) : MEM_HU(ctx->r5, -0X7FBC);")
    edit(56,"12478C","ctx->r5 = MEM_HU(ctx->r2, 0X0);",
         "ctx->r5 = ctx->r21 == 66 ? nm_venue_preview(rdram) + ctx->r16 : MEM_HU(ctx->r2, 0X0);")
    edit(46,"10808C","ctx->r17 = MEM_W(ctx->r17, 0X54AC);",
         "ctx->r17 = S32(nm_plate_layout(rdram, MEM_W(ctx->r17, 0X54AC)));")
    enter(39,"0DF42C","""    {
        uint32_t tile=nm_stage_tile(rdram,ctx->r4,ctx->r5);
        if (tile) { ctx->r2=S32(tile); return; }
    }""")
    edit(10,"025098","ctx->r6 = MEM_W(ctx->r6, 0X4DF0);",
         "ctx->r6 = S32(nm_sting_bat(rdram, ctx->r21, ctx->r16, ctx->r17, MEM_W(ctx->r6, 0X4DF0)));")
    edit(53,"116200","ctx->r18 = MEM_W(ctx->r18, -0X6804);",
         "ctx->r18 = S32(nm_venue_vs(rdram, MEM_W(ctx->r18, -0X6804)));")

    # The Pay Per View editor has its own venue field and two text paths.
    # Keep the event ID on the card, including cancel/revisit. Never use it to
    # index the ten-entry name, capacity, or gameplay layout tables.
    edit(52,"10DFCC","MEM_B(-0X7E64, ctx->r1) = ctx->r2;",
         "MEM_B(-0X7E64, ctx->r1) = nm_event_venue(ctx->r2);")
    enter(5,"00BBF0","    if (nm_event_extra(ctx->r4) && nm_venue_enabled()) { ctx->r2 = S32(nm_event_name(rdram,ctx->r4)); return; }")
    for unit,pc,reg in [(56,"1271E4",4),(60,"139BB8",2)]:
        edit(unit,pc,f"ctx->r2 = ctx->r{reg} < 0XA ? 1 : 0;",
             f"ctx->r2 = ctx->r{reg} < 0XA || (nm_event_extra(ctx->r{reg}) && nm_venue_enabled());")
    for pc,dst,src in [("139D78",2,2),("13AB6C",3,1),("13A348",4,4)]:
        load=f"ctx->r{dst} = MEM_BU(ctx->r{src}, -0X7E64);"
        edit(60,pc,load,load+f"\n    if (nm_venue_enabled()) ctx->r{dst} = nm_event_layout(ctx->r{dst});")

    for unit,code in units.items():
        if HEADER not in code:
            code=code.replace('#include "funcs.h"\n','#include "funcs.h"\n'+HEADER,1)
        (directory/f"funcs_{unit}.c").write_text(code)


if __name__ == "__main__":
    patch(Path(sys.argv[1]))
