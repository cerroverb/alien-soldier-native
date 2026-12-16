#!/usr/bin/env python3
"""The cost model checked offline against the oracle's timed VBlank captures (out/cycles/*.cap).

For each record (a frame's VBlank with its nested calls and their times) the frame's cost is
predicted as the native game would charge it, each ported routine's median (tools/hybrid/costs.txt,
tools/gen_cycles.py), the fixed parts of tools/hybrid/costs_fixed.txt plus the per-count terms the
routines' C charges in their loops, computed here from the record (MODELS), and the DMAs from the
recorded control-port writes as native/hal_native.c charges them. The prediction is compared with
the actual span, the median absolute error, and the lag frames (an actual span over a frame, or
the next record entering with v_frameReady 0) predicted, missed and false.

A record's nested vertical blank (a lag frame's, pc $20000A7A) and what runs inside it belong to
the next frame, left out of both sides.

usage, lagcheck.py FILE.cap... [--rom ROM] [--residuals N] [--frames LO-HI] [--missed]
--residuals N prints the N routines whose own time differs most from the model over the lag and
near-lag frames (the sum of |own - model|), --missed prints every lag frame missed or false with
its actual and predicted cost.
"""
import argparse, glob, gzip, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import protos  # noqa, E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
FRAME = 896040
NREGS = 18
IO_FLAGS = 0xC0000000
IRQ_FLAG = 0x20000000
VBLANK = 0xA7A

v_frameReady = 0xF704                   # (src/symbols_gen.h)
v_drawCount = 0xF75A
v_drawList = 0xED00
OBJECTS, OBJECTS_END = 0xC620, 0xDCA0
SHOTS = 0xBFC0
PRIORITIES, EFFECTS = 0x084EF4, 0x084FF2         # (src/sound.c, the sounds' priorities, the effects' pointers)
TR_ENVELOPE, TR_VOICE, TR_TIMER, TR_MOD_WAIT, TR_MOD_SPEED = 0x0A, 0x0B, 0x0E, 0x18, 0x19   # (a sound track's fields)


def load_symbols():
    """name -> address from src/symbols_gen.h (the disassembly's table may not be built)"""
    syms = {}
    for line in open(os.path.join(ROOT, 'src', 'symbols_gen.h')):
        m = re.match(r'#define SYM_(\w+) 0x([0-9A-Fa-f]+)u', line) or re.match(r'\s+(v_\w+) = 0x([0-9A-Fa-f]+),', line)
        if m:
            syms[m.group(1)] = int(m.group(2), 16)
    return syms


def load_costs(ported, costs_path):
    """address -> cycles a call as native/cycles.c charges it (the ported routines only)"""
    costs = {}
    for path in (costs_path, os.path.join(ROOT, 'tools', 'hybrid', 'costs_fixed.txt')):
        for line in open(path):
            if line.startswith('#') or not line.strip():
                continue
            f = line.split()
            costs[int(f[0], 16)] = int(f[1])
    return {a: c for a, c in costs.items() if a in ported}


HINT_CODE = 0xFFEE00          # v_hintCode, the H-interrupt's handler, copied there
HINT_EXCEPTION = 381          # its exception's master clocks, the oracle's 50-59 cycles by the clock's phase (m68kcpu.h m68ki_cycle_interrupts), 54.5 the mean


def w16(m, a):
    return m[a] << 8 | m[a + 1]


def live_objects(ram):
    return sum(1 for s in range(OBJECTS, OBJECTS_END, 0x60) if ram[s] | ram[s + 1])


class Model:
    """The per-count charges the routines' C makes (cpu_charge in their loops), for a routine's
    address, the cycles charged a count (counts from the record's ram_in, the call's registers at
    entry and the ROM, the record's RAM is the frame's at its start, close enough to the
    routine's)."""

    def __init__(self, rom, syms, ported=()):
        self.rom = rom
        self.syms = syms
        self.ported = set(ported)
        self.costs = {}                                   # (set by main, the routines' own costs, for a callee reached by bra)
        self.diff = b''                                   # (set by frame_cost, the call's changes, (u16 offset, old, new) a byte,
        self.parent = None                                #  and the routine it runs under)
        self.terms = {
            syms['CollideLists']: self.collide,
            syms['RunObjects']: self.run_objects,
            syms['BuildSprites']: self.build_sprites,
            syms['ShotHoming']: self.shot_homing,
            syms['MoveObjects']: self.move_objects,
            syms['StageMode']: self.stage_mode,
            syms['MessageDispatch']: self.message_dispatch,
            syms['HudSprites']: self.hud_sprites,
            syms['StageFlowB']: self.stage_flow_b,
            syms['DrawMapping']: self.draw_mapping,
            syms['DrawMappingDma']: self.draw_mapping_dma,
            syms['DrawPlayerSprites']: self.draw_player_sprites,
            syms['VBlankDma']: self.vblank_dma,
            syms['VdpWriteReg0']: lambda ram, regs: 66 if ram[self.syms['v_displayOn']] else 82,
            VBLANK: self.vblank_own,
            syms['GameFrame']: lambda ram, regs: (36 if w16(ram, self.syms['v_modeTimer']) else 22) + 46 + 38,
            syms['SpritesStart']: lambda ram, regs: (lambda c: c + c // 64)(4 + 8 + 12 + 64 * 26 + 4 + 12 + (10 if w16(ram, self.syms['v_reservedSprites']) else 16) + 76),
            syms['DrawListStart']: lambda ram, regs: 38 if ram[self.syms['v_paletteOff']] & 0x80 else 56,
            syms['DrawListEnd']: lambda ram, regs: 38 if ram[self.syms['v_paletteOff']] & 0x80 else 80,
            syms['Logos']: lambda ram, regs: 12 + 8 + 16 + 10 + 20 * 7 + 18 + 32,
            syms['LogosState']: lambda ram, regs: 50,
            syms['ClearSlots']: lambda ram, regs: (lambda c: c + c // 64)(24 + ((regs[7] & 0xFFFF) + 1) * 298),
            syms['SoundFadeOut']: self.fade_out,
            syms['FloorNearRows']: self.floor_near_rows,
            syms['FloorFarRows']: self.floor_far_rows,
            syms['Animate']: self.animate,
            syms['PlayerBox']: lambda ram, regs: (lambda c: c + c // 64)(38 if not w16(ram, 0xA45C) else 218 if ram[0xA40E] & 0x10 else 116),
            syms['PlayerAim']: self.player_aim,
            syms['PlayerSprites']: self.player_sprites,
            syms['HealthPickup']: self.health_pickup,
            syms['TintList']: self.tint_list,
            syms['SoundWritePan']: lambda ram, regs: (lambda t: (lambda c: c + c // 64)(38 if ram[t] & 4 else 88 if ram[t + 1] != 6 else 74 + 34 + 52 + 17 + 12 + 25 + 40 + 10 + 16))(regs[13] & 0xFFFF),
            syms['TintColour']: self.tint_colour,
            syms['SoundFreq']: self.sound_freq,
            syms['HoneyviperHeadArt']: lambda ram, regs: self.viper_art(ram, regs, True),
            syms['HoneyviperSegmentArts']: lambda ram, regs: self.viper_art(ram, regs, False),
            syms['Honeyviper']: lambda ram, regs: 170 + 170 // 64,    # (the path with a shake taken, HoneyviperRun's outcome is not in the RAM at entry)
            syms['SoundLoadVoice']: self.load_voice,
            syms['TintColours']: lambda ram, regs: (lambda c: c + c // 64)(34 + 44 * ((regs[5] & 0xFFFF) + 1) + 4 + 16),
            syms['SoundPanStep']: lambda ram, regs: 22 if ram[regs[13] & 0xFFFF] & 2 else 58,
            syms['SoundModulate']: self.modulate,
            syms['Force1BladeDraw']: self.force1_blade_draw,
            syms['Force1Blade']: self.force1_blade,
            syms['ShotKnock']: self.shot_knock,
            syms['PlayerStanding']: self.player_standing,
            syms['PlayerAirborne']: self.player_airborne,
            syms['PlayerFallingBack']: self.player_falling_back,
            syms['PlayerFlying']: self.player_flying,
            syms['DrawChunks']: self.draw_chunks,
            syms['SpawnObjects']: self.spawn_objects,
            syms['AnimateEffect']: self.animate_effect,
            syms['AnglesStep']: lambda ram, regs: (lambda c: c + c // 64)(24 + 42 * ((regs[7] & 0xFFFF) + 1)),
            syms['SoundPan2Step']: self.pan_step,
            syms['SoundPan3Step']: self.pan_step,
            syms['ShotsHitTerrain']: self.shots_terrain,
            syms['UpdateHud']: self.update_hud,
            # (charged by instruction in the native, the evaluator keeps their medians)
            syms['SoundFmNextNote']: lambda ram, regs: 158,
            syms['SoundFmNote']: lambda ram, regs: 294,
            syms['SoundNoteStart']: lambda ram, regs: 276,
            syms['SoundFmVolume']: lambda ram, regs: 460,
            syms['OffsetTiles']: self.offset_tiles,
            syms['RebaseTiles']: lambda ram, regs: (lambda c: c + c // 64)(((regs[7] & 0xFFFF) + 1) * (4 + 16 * 38 + 4 + 10) + 4 + 16),
            syms['SoundDriver']: self.sound_driver,
            syms['ShotsHitTargets']: self.shots_targets,
            syms['PlayerHitHostiles']: self.player_hostiles,
            syms['FlashColours']: self.flash,
            syms['RunShots']: lambda ram, regs: 804 + 119 * sum(1 for s in range(SHOTS, OBJECTS, 0x60) if ram[s] | ram[s + 1]) if ram[self.syms['v_paletteOff']] < 0x80 else 0,
            syms['SpecialHitsTargets']: self.special_targets,
            syms['MetaPlaceFrom']: self.meta_place_from,
            syms['ReadPads']: lambda ram, regs: 150 + 150 // 64,
            syms['CheckPause']: lambda ram, regs: 48 if not ram[0xF705] & 0x40 else 12 + 10 + 12 + 4 + 10 + (24 if ram[0xF705] & 1 else 10) + 10 + (24 if ram[0xF705] & 2 else 10) + 4 + 10 + 16,
            syms['RunJobs']: lambda ram, regs: 38 if not w16(ram, 0xF720) else 12 + 12 + 16 + 68 + 16 + 16,
            syms['RemapButtons']: lambda ram, regs: 42 if not ram[0xF705] & 0x40 else 166 + 166 // 64,
            syms['WeaponRanger']: self.weapon_ranger,
            syms['FireRanger']: self.fire_ranger,
            syms['FireBuster']: self.fire_buster,
            syms['DrawText']: self.draw_text,
            syms['SetupFloor']: self.setup_floor,
            syms['PlayerFrame']: self.player_frame,
            syms['FreeSlot28']: lambda ram, regs: self.free_slots(ram, 0xCF80, 8, 8, True),
            syms['FreeSlot20']: lambda ram, regs: self.free_slots(ram, regs[8] & 0xFFFF, 12, 0, True),
            syms['FreeSlot8']: lambda ram, regs: self.free_slots(ram, regs[8] & 0xFFFF, 4, 0, True),
            syms['FreeSlot4']: lambda ram, regs: self.free_slots(ram, regs[8] & 0xFFFF, 4, 0, False),
            syms['FreeSlot28Down']: lambda ram, regs: self.free_slots(ram, 0xD9A0, 28, 8, False, -0x60),
            syms['SoundFmNoteFreq']: self.fm_note_freq,
            syms['SoundPsgNoteFreq']: self.psg_note_freq,
            syms['SoundPsgSetVolume']: self.psg_set_volume,
            syms['MetaScreen']: lambda ram, regs: (lambda c: c + c // 64)(6 * 12 + ((regs[7] & 0xFFFF) + 1) * 74 + 4 + 16),
            syms['SoundDacTrack']: self.dac_track,
            syms['SoundTempo']: lambda ram, regs: (38 if not ram[self.syms['v_sndTempo']] else 62 if ram[self.syms['v_sndTempoCount']] != 1 else 80 + sum(26 + (24 if ram[0xF840 + 0x30 * k] & 0x80 else 10) for k in range(10)) + 4 + 16),
            syms['SoundPsgEnvelope']: lambda ram, regs: 143 if ram[(regs[13] + TR_VOICE) & 0xFFFF] else 0,
            syms['ShotShadow']: self.shadow,
            syms['DrawSpriteList']: self.sprite_list,
            syms['ClearTilesVram']: lambda ram, regs: self.clear_vram(ram, 0x6000),
            syms['ClearPlaneA']: lambda ram, regs: self.clear_vram(ram, 0x800),
            syms['ClearPlaneB']: lambda ram, regs: self.clear_vram(ram, 0x800),
            syms['ClearHScrollVram']: lambda ram, regs: self.clear_vram(ram, 0x200),
            syms['ClearSpritesVram']: lambda ram, regs: self.clear_vram(ram, 0x140),
            syms['RleRun']: lambda ram, regs: self.rle_run(ram, regs[9])[1],
            syms['RleChunk']: self.rle_chunk,
            syms['HScrollPlane']: self.hscroll_plane,
            syms['TerrainAt']: self.terrain_at,
            syms['BlinkTimed']: self.blink_timed,
            syms['Force1Script']: self.force1_script,
            syms['Force1Ghost']: self.force1_ghost,
            syms['DrawWeaponLine']: self.draw_weapon_line,
            syms['PlayerPalette']: lambda ram, regs: (lambda lost, f, shot: (lambda c: c + c // 64)(
                12 + (8 + 12 + 10 + 8 + 8 + 8 + 8 + 4 + 10 if not lost and not f & 0x10 and not f & 3 else
                      (10 if lost else 8 + 12 + 10 + 10 if f & 0x10 else 8 + 12 + 10 + 8 + 8 + 10) + 8 + 4 + 12 + (20 if shot else 10))
                + 8 + 8 + 80 + 16))(w16(ram, 0x8304), w16(ram, 0xA000), w16(ram, 0xA22A)),
            syms['VScrollPlane']: lambda ram, regs: 9 * 20 if regs[5] & 8 else 30 * 20 if regs[5] & 0x20 else 0,
            syms['SoundPlayRequest']: self.sound_request,
            # the YM2612's busy waits, which the native charges as the flag is polled (hal_native.c), their mean here, the records' mean less the instructions
            syms['SoundYm1']: lambda ram, regs: 211 + 36,
            syms['SoundFmTrack']: self.fm_track,
            syms['SoundPsgTrack']: self.psg_track,
            syms['SoundYm2']: lambda ram, regs: 211 + 42,
        }

    def move_objects(self, ram, regs):
        """the 68000's instruction times of MoveObjects' own code (frontend_game.c), the refresh added"""
        if ram[self.syms['v_paletteOff']] & 0x80:
            return 36
        t = 12 + 10 + 12 + 12 + 8 + 8 + 22 + 12 + 12 + 12 + 12 + 12 + 12 + 20 + 20
        dx = (w16(ram, 0xA900) - w16(ram, 0xA928)) & 0xFFFF
        dy = (w16(ram, 0xA904) - w16(ram, 0xA92C)) & 0xFFFF
        lock = ram[0xA959]
        t += 16 + (12 if lock & 0x40 else 10) + 16 + (12 if lock & 0x80 else 10)
        if lock & 0x40:
            dx = 0
        if lock & 0x80:
            dy = 0
        cam = dx or dy
        t += 4 + 10 if dx else 4 + 8 + 4 + (12 if dy else 10)
        t += (24 if cam else 16) + 8 + 12 + (8 + (3 if cam else 2) * 18 if ram[0xA402] else 10)
        n = w16(ram, v_drawCount)
        t += 12
        if not n:
            return t + 10 + 16
        t += 8 + 4 + 8
        for i, f in enumerate(self.draw_flags(ram)):
            t += 8 + 12 + (10 if i < n - 1 else 14)
            if not f:
                t += 10
                continue
            t += 8 + 6 + 6 + (48 if f & 8 else 10) + (48 if f & 4 else 10)
            if cam:
                t += 6 + (40 if f & 1 else 10)
        t += 16
        return t + t // 64

    def draw_mapping(self, ram, regs):
        """the 68000's instruction times of DrawMapping (sprites.c), the refresh added, the
        sprite count (d4) and the pieces' x are not known here, the count is taken as under the
        limit, the x as on screen"""
        obj = regs[13] & 0xFFFF
        attr = w16(ram, (obj + 0xE) & 0xFFFF)
        c = 12 + 4 + 8 + 8 + 12 + 12 + 12 + (10 if ram[(obj + 3) & 0xFFFF] & 0x80 else 8 + 12)
        y0 = w16(ram, (obj + 0x14) & 0xFFFF)
        if not ram[(obj + 3) & 0xFFFF] & 0x80:
            y0 = (y0 - w16(ram, self.syms['v_cameraY'])) & 0xFFFF
        if y0 >= 0x200:
            return c + 8 + 10 + 16
        if w16(ram, (obj + 0x10) & 0xFFFF) >= 0x220:
            return c + 8 + 8 + 8 + 10 + 16
        c += 8 + 8 + 8 + 8 + 12 + 8 + 4 + 12 + 12 + 10 + (10 + 8 + 4 + 10 if attr & 0x800 else 8 + 8 + 10)
        a4 = regs[12] & 0xFFFFFF
        while True:
            c += 8 + 8 + 8 + 8 + 4 + 4 + 8 + 4 + 10 + (8 + 36 if attr & 0x1000 else 10) + 4 + 4 + 4 + 4 + 12 + 8 + 4 + 8
            if attr & 0x800:
                c += 4 + 12 + 4 + 8 + 4
            c += 4 + 8 + 8 + 10 + 4
            if self.bus8(ram, a4) & 0x80:
                c += 10 + 8 + 4 + 4 + 8 + 8
                break
            c += 8 + 4 + 4 + 8 + 8
            a4 += 6
        c += 12 + 16
        return c + c // 64

    def fm_track(self, ram, regs):
        """the 68000's instruction times of SoundFmTrack (sound.c) from the track's bytes (a5) at
        the frame's start, SoundFmNextNote's unwinding and the note fill's return are not seen
        (their paths are 58 and 44 cycles)"""
        t = regs[13] & 0xFFFF
        f = ram[t]
        if ram[t + 0x0E] == 1:
            c = 16 + 8 + 16 + 18 * 3 + 10 + 12 + (10 + 16 if f & 2 else 8 + 12 + (10 + 16 if f & 4 else 8 + 4 + 12 + 8 + 10))
        else:
            c = 16 + 10 + 18 * 3 + 10 + 12
            if not ram[t + 0x0A]:
                c += 10 + 16
            elif f & 2:
                c += 12 + 12 + 10 + 16
            elif f & 4:
                c += 12 + 12 + 12 + 12 + 10 + 16
            else:
                c += 12 + 12 + 12 + 12 + 12 + 18 + 12 + (8 + 16 + 12 if ram[self.syms['v_sndFm3Special']] else 10) + 4 + 22 + 8 + 18 + 4 + 8 + 18 + 16
        return c + c // 64

    def run_objects(self, ram, regs):
        """the 68000's instruction times of RunObjects' own code (player_objects.c), the refresh
        added, the objects' flags and places are the frame's (their routines run in between)"""
        c = 8
        for s in range(OBJECTS, OBJECTS_END, 0x60):
            c += 8 + 8 + 10 + (10 if s + 0x60 < OBJECTS_END else 8)
            t = w16(ram, s)
            if not t:
                c += 10
                continue
            c += 8 + 8 + (10 if t == 0x10 else 8 + 4 + 16 + 16) + 16
            f = ram[s + 2]
            if f & 0x10:
                c += 10 + 18 + 10
            elif not f & 2:
                c += 8 + 16 + 10 + 12 + 8 + 12
            elif (w16(ram, s + 0x10) - 0x60) & 0xFFFF > 0x180:
                c += 8 + 16 + 8 + 12 + 8 + 8 + 10 + 18 + 10
            elif (w16(ram, s + 0x14) - 0x40) & 0xFFFF <= 0x130:
                c += 8 + 16 + 8 + 12 + 8 + 8 + 8 + 12 + 8 + 8 + 10 + 12 + 8 + 12
            else:
                c += 8 + 16 + 8 + 12 + 8 + 8 + 8 + 12 + 8 + 8 + 8 + 18 + 10
        c += 16
        return c + c // 64

    def build_sprites(self, ram, regs):
        """the 68000's instruction times of BuildSprites' own code (sprites.c), the refresh added,
        the sprite count is taken as under the limit, a plain sprite as on screen"""
        c = 12 + (12 + 18 if not ram[self.syms['v_spritesStarted']] else 10) + 12 + 24 + 12 + 12 + 8 + 18 + 12
        n = min(w16(ram, v_drawCount), 0x80)
        c += 10 if not n else 12 + 4 + 8
        for i in range(n):
            obj = w16(ram, v_drawList + 2 * i)
            f = ram[(obj + 2) & 0xFFFF]
            c += 8 + 12 + (10 if i + 1 < n else 14)
            if not f & 0x80:
                c += 10 + (10 if not f else 8 + 4 + 10 if not f & 0x40 else 8 + 4 + 8 + 4 + 10 if not f & 0x20 else 8 + 4 + 8 + 4 + 8 + 16 + 16 + 10 + 100)   # (Animate by bra, its time is this routine's in the records)
            elif not f & 0x40:                            # a plain sprite (sprites.c draw_sprite), the count taken as under the limit
                c += 8 + 4 + 10 + 8 + 8 + 12 + 4 + 12 + 12
                y = (self.sx8(ram[(obj + 0xB) & 0xFFFF]) + w16(ram, (obj + 0x14) & 0xFFFF)) & 0xFFFF
                if ram[(obj + 3) & 0xFFFF] & 0x80:
                    c += 10
                else:
                    c += 8 + 12
                    y = (y - w16(ram, self.syms['v_cameraY'])) & 0xFFFF
                c += 8
                if y >= 0x200:
                    c += 10 + 10
                else:
                    c += 8 + 12 + 4 + 12
                    x = (self.sx8(ram[(obj + 0xA) & 0xFFFF]) + w16(ram, (obj + 0x10) & 0xFFFF)) & 0xFFFF
                    if not x:
                        c += 10 + 10
                    elif x >= 0x220:
                        c += 8 + 8 + 10 + 10
                    else:
                        c += 8 + 8 + 8 + 12 + 8 + 4 + 12 + 12 + 8 + 12 + 4 + 4 + 8 + 16 + 8 + 12 + 10
            else:
                c += 8 + 4 + 12 + 16 + 4 + (8 + 18 if f & 0x20 else 10) + 4 + 18 + 4
        c += 12 + 12 + 10 + 8 + 12 + 12 + 4 + 8 + 12 + (10 if w16(ram, self.syms['v_reservedSprites']) else 12 + 4) + 12 + 8 + 4
        used = {ram[0xA420] & 0xFC} | {ram[(w16(ram, v_drawList + 2 * i) + 0x20) & 0xFFFF] & 0xFC for i in range(n) if ram[(w16(ram, v_drawList + 2 * i) + 2) & 0xFFFF] & 0x80}
        used = len(used)                                  # (the buckets this frame's sprites fall in, SpritesStart emptied them)
        c += used * (8 + 8 + 12 + 8 + 8) + (64 - used) * (8 + 10 + 8) + 63 * 10 + 14 + 16 + 16 + 16
        return c + c // 64

    def shot_homing(self, ram, regs):
        """the 68000's instruction times of ShotHoming (player_shots.c) from the shot's bytes at
        the frame's start, the steering's branches are taken as the middle path"""
        syms = self.syms
        s = regs[13] & 0xFFFF
        f22, f23 = ram[(s + 0x22) & 0xFFFF], ram[(s + 0x23) & 0xFFFF]
        if f22 & 0x80 or f23 & 0x10:
            return (20 + 10 if f22 & 0x80 else 20 + 8 + 20 + 8) + 16 + 24 + 24 + 24 + 12
        c = 20 + 8 + 20 + 10 + 16
        timer = (w16(ram, (s + 0x48) & 0xFFFF) - 1) & 0xFFFF
        if timer >= 0x8000:
            c += 12 + 16
            if timer < 0xFFF1:
                return c + 8 + 20 + 16
            c += 10 + 4 + 16
            odd = ram[syms['v_gameFrames'] + 1] & 1
            bit = bool(s & 0x20)
            c += 10 + 10 + (8 if bit else 10) if odd else 12 + 10 + (8 + 10 if bit else 10)
            if odd == bit:
                c += 12 + (8 + 12 + 10 if not w16(ram, syms['v_homingTarget']) else 10 + 14 + 4 + 12 + 12 + 12 + 12 + 20 + 8 + 12 + 12)
                c += 8 + 12 + 8 + 4 + 12 + 8 + 8 + 9 + 16 + 5
        else:
            c += 10
        shift = w16(ram, syms['v_homingShift']) & 63
        c += 12 + 8 + 12 + 8 + 16 + 18 + 18 + 12 + 2 * (8 + 2 * shift) + 16 + 16 + 12
        c += 10 if timer >= 0x8000 else 8 + 4
        c += 8 + 14 + 12 + 12 + 12 + 8 + (10 if timer >= 0x8000 and timer & 0xE < 4 else 8) + 16 + 16 + 16
        return c + c // 64

    def draw_mapping_dma(self, ram, regs):
        """the 68000's instruction times of DrawMappingDma (sprites.c), the refresh added, the
        sprite count is taken as under the limit, the pieces' x as on screen"""
        obj = regs[13] & 0xFFFF
        attr = w16(ram, (obj + 0xE) & 0xFFFF)
        c = 12 + 4 + 8 + 8 + 12 + 12 + 12 + (10 if ram[(obj + 3) & 0xFFFF] & 0x80 else 8 + 12)
        y0 = w16(ram, (obj + 0x14) & 0xFFFF)
        if not ram[(obj + 3) & 0xFFFF] & 0x80:
            y0 = (y0 - w16(ram, self.syms['v_cameraY'])) & 0xFFFF
        if y0 >= 0x200:
            return c + 8 + 10 + 16
        if w16(ram, (obj + 0x10) & 0xFFFF) >= 0x220:
            return c + 8 + 8 + 8 + 10 + 16
        c += 8 + 8 + 8 + 8 + 12 + 8 + 4 + 12 + 12 + 10 + (10 + 8 + 4 if attr & 0x800 else 8 + 8 + 10)
        a4 = regs[12] & 0xFFFFFF
        while True:
            c += 8 + 8 + 8 + 12 + 12 + 4 + 4 + 4 + 8 + 4 + 10 + (8 + 44 if attr & 0x1000 else 10) + 4 + 8 + 4 + 8 + 4 + 8 + 4 + 4 + 8 + 8 + 4 + 8
            if attr & 0x800:
                c += 4 + 12 + 4 + 8 + 4
            c += 4 + 8 + 8 + 10 + 8 + 4
            if self.bus8(ram, a4) & 0x80:                 # (the player's mappings are in RAM)
                c += 8
                break
            c += 10
            a4 += 8
        c += 12 + 16
        return c + c // 64

    def draw_player_sprites(self, ram, regs):
        """the 68000's instruction times of DrawPlayerSprites' own code (sprites.c), the refresh
        added, the DMA list's length is the last frame's (+$E0 on)"""
        obj = regs[13] & 0xFFFF
        f = w16(ram, (obj + 2) & 0xFFFF)
        if not f & 0x8000:
            return 12 + 12 + 8 + 16 + 10 if f else 12 + 12 + 10 + 16
        if not (w16(ram, (obj + 8) & 0xFFFF) | w16(ram, (obj + 10) & 0xFFFF)):
            return 12 + 10 + 16 + 10 + 16
        c = 12 + 10 + 16 + 12 + 4 + 18 + 10
        if f & 0x20:
            return c + 10
        c += 12 + 8 + 18 + 12 + 16 + 18 + 8 + 6 + 12 + 12 + 12       # (the mapping taken as new, the list queued)
        n = 1
        c += n * (12 + 20 + 6 + 8) + 12 + 16
        return c + c // 64

    def vblank_dma(self, ram, regs):
        """the 68000's instruction times of VBlankDma (vdp.c) beside its DMAs, the refresh added"""
        syms = self.syms
        c = 14 + 16 + 12 + 12 + 12 + 8 + 12 + 20 + 36 + 24 + 32 + 12
        if not ram[syms['v_displayOn']]:
            c += 12 + 12 + 20 + 12 + 12 + 4 + 4 + 4 + 8 + 32 * 22 + 4 + 10
        else:
            c += 10 + 12 + 20 + 36 + 24 + 32
        c += 8 + 12 + 6
        q = w16(ram, syms['v_dmaQueue'])
        if q != 0xF400:
            n = (0xF400 - q) // 16
            c += 12 + n * (60 + 24 + 6 + 10) - 2 + 12 + 12
        else:
            c += 10
        r11 = ram[syms['v_vdpRegs'] + 23]
        c += 12 + 16 + (10 + 20 if r11 & 2 else 8 + 20 + 10) + 36 + 24 + 32
        c += 12 + 16 + (10 + 20 if r11 & 4 else 8 + 20 + 10) + 36 + 24 + 32
        for at in (0x84A0, 0x8560, 0x8500):
            c += 8 + 8 + (8 + 60 + 24 if w16(ram, at) else 10)
        c += 12
        t = w16(ram, 0xA21E)
        c += 8 + 16 + 8 + 16 + 8 + 60 + 24 if t == 1 else 8 + 16 + 10 if t else 10
        c += 12 + 14 + 8 + 16 + 16 + 16
        return c + c // 64

    def psg_track(self, ram, regs):
        """the 68000's instruction times of SoundPsgTrack (sound.c) from the track's bytes (a5) at
        the frame's start, a note's end is taken as a plain volume (the envelope's walk is not
        followed here)"""
        t = regs[13] & 0xFFFF
        f = ram[t]
        if ram[t + 0x0E] == 1:
            c = 16 + 8 + 16 + 18 + 18 + 10 + 12 + 4 + 12 + (10 if not ram[t + 0x0B] else 8 + 8 + 4 + 10 + 18 + 4 + 12 + 16 + 14 + 10 + 4 + 8 + 10)
        else:
            c = 16 + 10 + 18 * 3 + 10 + 12
            if not ram[t + 0x0A]:
                c += 10 + 16
            elif f & 2:
                c += 8 + 12 + 10 + 16
            elif f & 4:
                c += 8 + 12 + 8 + 12 + 10 + 16
            else:
                c += 8 + 12 + 8 + 12 + 8 + 18 + 12 + 8 + (8 + 8 if ram[t + 1] == 0xE0 else 10) + 4 + 8 + 4 + 14 + 8 + 32 + 16
        return c + c // 64

    @staticmethod
    def sx8(v):
        return v - 0x100 if v & 0x80 else v

    @staticmethod
    def divu_cycles(dst, divisor):
        """the 68000's divu.w time as the oracle's core counts it, the ea's aside (hal.h divu_cycles)"""
        if not divisor:
            return 0
        if dst // divisor > 0xFFFF:
            return 10
        c, src = 76, divisor << 16
        for _ in range(15):
            if dst & 0x80000000:
                dst = ((dst << 1) - src) & 0xFFFFFFFF
            else:
                dst = (dst << 1) & 0xFFFFFFFF
                c += 4
                if dst >= src:
                    dst -= src
                    c -= 2
        return c

    def update_hud(self, ram, regs):
        """the 68000's instruction times of UpdateHud's own code (stages_hud.c, the timer, the
        boss counter, the timer's and boss's lines or the health's, QueueWeaponArt, DrawWeaponLine,
        HudDigits and QueueSoundUnless2 theirs), the RAM it changes followed"""
        sy = self.syms
        m = bytearray(ram)
        sx = lambda v: v - 0x10000 if v & 0x8000 else v
        put = lambda a, v: m.__setitem__(slice(a, a + 2), bytes(((v >> 8) & 0xFF, v & 0xFF)))
        put(sy['v_vblankCount'], (w16(m, sy['v_vblankCount']) + 1) & 0xFFFF)   # GameFrame's count, its own code (not a finished call's diff)
        fill = lambda n: 18 * n + 22
        def fill_to(to, end):
            n = ((((end - to) & 0xFFFF) >> 1) - 1) & 0xFFFF
            return 34 if n & 0x8000 else 40 + fill(n)

        def bcd_dec(v):
            res = (v & 0xF) - 1
            corf = 6 if res > 0xF or res < 0 else 0
            res = (res & 0xFFFFFFFF) + (v & 0xF0)
            res &= 0xFFFFFFFF
            if res > 0xFF:
                res += 0xA0
            return (res - corf) & 0xFF
        line_dma = 116
        pause, timer = m[sy['v_pauseFlags']], sy['v_timer']
        c = 3 * 24 + 10 + 12
        if pause & 0x80:
            c += 10
        elif m[sy['v_timerStop']] & 1:
            c += 8 + 16 + 10
        elif not w16(m, timer):
            c += 8 + 16 + 8 + 12 + 10
        elif not w16(m, sy['v_freeze']) & 0x8000:
            c += 8 + 16 + 8 + 12 + 8 + 12 + 10
        else:
            c += 8 + 16 + 8 + 12 + 8 + 12 + 8
            f = (m[sy['v_timerFrames']] - 1) & 0xFF
            m[sy['v_timerFrames']] = f
            if not f & 0x80:
                c += 26
            else:
                m[sy['v_timerFrames']] = 0x3B
                c += 16 + 8 + 16 + 4 + 12 + 4 + 6 + 8
                s = bcd_dec(m[timer + 1])
                if s == 0x99:
                    c += 8 + 12 + 4 + 6 + 8
                    mm = bcd_dec(m[timer])
                    if mm == 0x99:
                        put(timer, 0)
                        c += 8 + 16 + 10
                    else:
                        m[timer], m[timer + 1] = mm, 0x59
                        c += 10 + 12 + 8 + 12
                else:
                    m[timer + 1] = s
                    c += 10 + 12
        n = w16(m, sy['v_bossCounter'])
        c += 20 + 12
        if not n:
            c += 10
        elif n & 0x8000:
            c += 8 + 8 + 16 + 10
        elif sx((n - w16(m, sy['v_bossCounterMax'])) & 0xFFFF) >= 0:
            c += 8 + 10 + 12 + 8 + 20 + 20
        else:
            c += 8 + 10 + 12 + 10
        c += 18 + 12
        if m[sy['v_messageOn']] & 0x80:
            c += 8 + 16
            return c + c // 64
        hud, pads = m[sy['v_hudFlags']], m[0xFF30]
        if hud & 1:
            c += 10 + 12 + 16 + 10
            # the timer's line
            c += 18 + 12
            t0, t1 = m[timer], m[timer + 1]
            if t0:
                c += 10 + 138
            elif not (t1 - 0x30) & 0x80:
                c += 8 + 16 + 10 + 138
            elif m[sy['v_timerStop']] & 1:
                c += 8 + 16 + 8 + 16 + 10 + 138
            else:
                c += 8 + 16 + 8 + 16 + 8 + 16
                wv = (w16(m, sy['v_timerWarn']) - 1) & 0xFFFF
                if wv & 0x8000:
                    c += 8 + 16 + 8 + 20 + 10 + 8 + 5 * 8 + 10
                else:
                    c += 10 + 138
            # the boss's line
            c += 8 + 16
            if pads & 8:
                return (lambda c: c + c // 64)(c + 8 + 8 + 5 * 8 + 8 + 4 + 10 + fill(22) + line_dma)
            c += 10 + 12
            shown, bh = sy['v_bossShown'], sy['v_bossHealth']
            if not pause & 0x80:
                c += 8 + 12 + 12
                d = (w16(m, shown) - w16(m, bh)) & 0xFFFF
                if d & 0x8000:
                    if not (d - 0xFF00) & 0x8000:
                        put(shown, w16(m, bh)); c += 8 + 8 + 10 + 20 + 10
                    else:
                        put(shown, (w16(m, shown) + 0x100) & 0xFFFF); c += 8 + 8 + 8 + 20 + 10
                else:
                    if not (d - 0x100) & 0x8000:
                        put(shown, (w16(m, shown) - 0x100) & 0xFFFF); c += 10 + 8 + 10 + 20
                    else:
                        put(shown, w16(m, bh)); c += 10 + 8 + 8 + 20 + 10
            else:
                c += 10
            c += 12
            if w16(m, sy['v_targets']):
                c += 10 + 4 + 16
                if not hud & 2:
                    c += 8 + 12 + 8 + 12 + 8 + 22 + 8 + 4 + 18 + 4
                    k = 22
                else:
                    c += 10
                    k = 26
                c += 8 + fill(k) + 10
            elif pads & 4:
                c += 12 + 16 + 8 + 8 + 12 + 10 + 8 + 22 + 8 + 4 + 18
                c += 12 + 12 + 10 + 8 + 22 + 8 + 4 + 18
                c += 4 + 8 + fill(18) + 10
            else:
                c += 12 + 16 + 10 + 4 + 12 + 4
                left, h = 28, (w16(m, shown) - 1) & 0xFFFF
                if not h & 0x8000:
                    c += 8 + 4 + 22 + 10 + 4 + 20 + 8 + 8 + 4
                    full = sx(h) >> 10
                    left -= full
                    full -= 1
                    c += 8 + 8 + fill(full) if full >= 0 else 10
                    c += 8 + 4
                    left -= 1
                else:
                    c += 10
                left -= 1
                c += 4 + (8 + 8 + fill(left) if left >= 0 else 10)
            c += line_dma
            return c + c // 64
        # the health's line (DrawWeaponLine first, its own)
        c += 10 + 12 + 16 + 12 + 18
        to = 0x84B0
        c += 12
        if pause & 0x80 and pause & 1 and not m[sy['v_padHeld']] & 0x10:
            c += 8 + 16 + 8 + 16 + 8 + 10 + 8 + 5 * 12 + 8 + 8 + 4 + 18
            to += 10 + 16                    # HudDigits, 4 bytes, 8 digits
            c += 12 + 12 + 10 + fill_to(to + 4, 0x84D8) + line_dma
            return c + c // 64
        c += 10 + 8 + 16
        if pads & 0x10:
            c += 8 + 8 + 5 * 8 + 10 + fill_to(to + 10, 0x84D8) + line_dma
            return c + c // 64
        c += 10 + 16
        dt = sy['v_healthDeltaTimer']
        tv = (w16(m, dt) - 1) & 0xFFFF
        if tv & 0x8000:
            tv = 0xFFFF; c += 8 + 16
        else:
            c += 10
        c += 12 + 4 + 12
        hs, hp = sy['v_healthShown'], sy['v_health']
        d = (w16(m, hs) - w16(m, hp)) & 0xFFFF
        if d & 0x8000:
            if not (d - 0xFFF0) & 0x8000:
                put(hs, w16(m, hp)); c += 8 + 8 + 10 + 20 + 10
            else:
                put(hs, (w16(m, hs) + 0x10) & 0xFFFF); c += 8 + 8 + 8 + 20 + 10
        else:
            if not (d - 8) & 0x8000:
                put(hs, (w16(m, hs) - 8) & 0xFFFF); c += 10 + 8 + 10 + 20
            else:
                put(hs, w16(m, hp)); c += 10 + 8 + 8 + 20 + 10
        c += 4 + 16
        vbl = w16(m, sy['v_vblankCount'])
        if (w16(m, hp) - 2) & 0x8000:
            c += 8 + 12 + 10
            if not vbl & 0x10:
                c += 8 + 8
                if not vbl & 3:
                    c += 8 + 8 + fill(19) + 10 + line_dma
                    return c + c // 64
        c += 10 + 12
        if not w16(m, 0x8304):
            c += 8 + 16
            if not hud & 2:
                c += 8 + 8 + fill(19) + 10 + line_dma
                return c + c // 64
        c += 10 + 16
        if pads & 1:
            c += 8 + 8 + 12 + 8 + 8 + 22 + 8 + 4 + 18 + 12 + 12 + 8 + 8 + 22 + 8 + 4 + 18 + 12 + 10
            to += 8 + 2 + 8 + 2       # HudDigits, 4 digits each
        else:
            c += 10 + 12 + 18 + 12 + 4
            left, h = sx(w16(m, sy['v_healthMax'])) >> 6, (w16(m, hs) - 1) & 0xFFFF
            if not h & 0x8000:
                c += 8 + 4 + 18 + 4 + 12 + 8 + 8 + 4
                full = sx(h) >> 6
                left -= full
                full -= 1
                if full >= 0:
                    c += 8 + 8 + fill(full); to += 2 * (full + 1)
                else:
                    c += 10
                c += 8 + 4
                to += 2
                left -= 1
            else:
                c += 10
            left -= 1
            c += 4
            if left >= 0:
                c += 8 + 8 + fill(left); to += 2 * (left + 1)
            else:
                c += 10
        to &= 0xFFFF
        c += 12
        on = False
        if not tv & 0x8000:
            c += 8 + 12 + 8
            if sx((tv - 0x12) & 0xFFFF) < 0:
                c += 10; on = True
            else:
                c += 8 + 16
                if not hud & 4:
                    c += 8; on = True
        if on:
            delta = w16(m, sy['v_healthDelta'])
            c += 8 + 12 + 12 + (10 if delta & 0x8000 else 8 + 8)
            at = 0x05A43E + sx(((delta & 0x7FFF) << 1) & 0xFFFF)
            v = w16(self.rom, at)
            hundreds, tens = (v >> 8) & 0xF, (v >> 4) & 0xF
            c += 8 + 8 + 8 + 14 + 8 + (8 + 4 + 8 if hundreds else 10) + 14 + 14 + 8 + 4
            c += 10 + 4 + 8 if hundreds else 8 + 4 + 8 + 4 + 8 if tens else 8 + 4 + 10
            c += 14 + 8 + 4 + 8
            to += 2 + (2 if hundreds else 0) + (2 if hundreds or tens else 0) + 2
        else:
            c += 10
        c += fill_to(to, 0x84D8) + line_dma
        return c + c // 64

    def shots_terrain(self, ram, regs):
        """the 68000's instruction times of ShotsHitTerrain (player_collide.c), the 4 slots from
        a5, $C0 apart"""
        s = regs[13] & 0xFFFF
        cx, cy = (w16(ram, 0xA900) - 0x80) & 0xFFFF, (w16(ram, 0xA904) + 0x80) & 0xFFFF
        c = 76 + 3 * 10 + 14 + 4 * 8 + 16
        for n in range(4):
            a = (s + 0xC0 * n) & 0xFFFF
            if not w16(ram, a):
                c += 18
            elif not ram[a + 0x21] & 0x40:
                c += 46
            elif ram[a + 0x23] & 0x40:
                c += 70
            else:
                x = (w16(ram, a + 0x10) + cx) & 0xFFFF
                x = (x - 0x10000 if x & 0x8000 else x) >> 2 & 0x7E
                cell = (x + (((w16(ram, a + 0x14) - cy) << 4) & 0x1F80)) & 0xFFFF
                tile = w16(ram, cell) & 0x7FF
                kind = ram[0x7800 + tile]
                c += 190 if not kind else 202 if (kind - 4) & 0x80 else 220
        return c + c // 64

    def meta_place_from(self, ram, regs):
        """the 68000's instruction times of MetaPlaceFrom (enemies_meta.c), the root at a5, d7 + 1
        parts from a4, $60 apart"""
        def muls(src):
            t, c = ((src << 1) ^ src) & 0xFFFF, 38
            while t:
                c += 2 * (t & 1)
                t >>= 1
            return c
        root, part, n = regs[13] & 0xFFFF, regs[12] & 0xFFFF, regs[7] & 0xFFFF
        flip, base, grow = w16(ram, root + 0x54), w16(ram, root + 0x56), w16(ram, root + 0x50)
        c = 76
        for _ in range(n + 1):
            c += 32
            a = (w16(ram, part + 0x56) + base) & 0xFFFF
            if not (w16(ram, part + 0x4C) | w16(ram, part + 0x4E)):
                c += 10
            else:
                at = (a + w16(ram, part + 0x50) - 0x10) & 0x1FE
                c += 8 + 60 + (10 if at >= 0x100 else 16) + 8 + (10 if (flip - 0x100) & 0x8000 else 16) + 86
            r = (w16(ram, part + 0x54) + grow) & 0xFFFF
            c += 16 + (12 if r & 0x8000 else 10) + 54
            r = 0 if r & 0x8000 else r
            c += 2 * muls((r << 2) & 0xFFFF) + 88 + 10
            part = (part + 0x60) & 0xFFFF
        return c + c // 64

    @staticmethod
    def pan_step(ram, regs):
        """the 68000's instruction times of SoundPan2Step / SoundPan3Step (sound.c), the track at a5"""
        t = regs[13] & 0xFFFF
        if ram[t + 0x24] != ram[t + 0x23]:
            c = 200
        elif not (ram[t + 0x22] - ram[t + 0x21]) & 0x80:
            c = 264
        else:
            c = 116 if ram[t + 0x1F] == 2 else 302
        return c + c // 64

    def draw_chunks(self, ram, regs):
        """the 68000's instruction times of DrawChunks (stages_scroll.c), the descriptor at a0"""
        a = regs[8] & 0xFFFFFF
        rd8 = lambda x: ram[x & 0xFFFF] if x >= 0xFF0000 else self.rom[x]
        w, h = rd8(a + 4), rd8(a + 5)
        c = 182 + (h + 1) * (942 + 480 * (w + 1)) + 4 + 12 + 16
        c += 8 + 94 + 4 * (h + 1) * (8 + 4 * (w + 1) * 32 + 4 + 22) + 4 + 16 if rd8(a + 1) & 1 else 26
        return c + c // 64

    def spawn_objects(self, ram, regs):
        """the 68000's instruction times of SpawnObjects' own code (player_objects.c)"""
        rd = lambda x: w16(ram, x & 0xFFFF) if x >= 0xFF0000 else w16(self.rom, x)
        e = w16(ram, 0xA20E) << 16 | w16(ram, 0xA210)
        if e & 0x80000000:
            return 42
        if w16(ram, 0xA910) & 0x8000:
            return 63
        lim, c = (w16(ram, 0xA900) + 0x140) & 0xFFFF, 48 + 70
        sx = lambda v: v - 0x10000 if v & 0x8000 else v
        for _ in range(16):
            if sx(lim) < sx(rd(e & 0xFFFFFF)):
                break
            c += 72
            e += 12
        return c + c // 64

    def animate_effect(self, ram, regs):
        """the 68000's instruction times of AnimateEffect (frontend_combat.c), the object at a5"""
        o = regs[13] & 0xFFFF
        if (w16(ram, o + 0x4C) - 1) & 0xFFFF:
            return 42
        a = (w16(ram, o + 0x48) << 16 | w16(ram, o + 0x4A)) & 0xFFFFFF
        v = w16(ram, a & 0xFFFF) if a >= 0xFF0000 else w16(self.rom, a)
        c = 98 if v & 0x8000 else 172
        return c + c // 64

    @staticmethod
    def modulate(ram, regs):
        """the 68000's instruction times of SoundModulate (sound.c), the track at a5"""
        t = regs[13] & 0xFFFF
        if not ram[t + 0x0A] & 0x80:
            c = 42
        elif ram[t + 0x18]:
            c = 76
        elif (ram[t + 0x19] - 1) & 0xFF:
            c = 86
        else:
            c = 214 if ram[t + 0x1B] else 180
        return c + c // 64

    def atan2(self, dx, dy):
        """ui_math.c's atan2_angle, the angle of (dx, dy), $10000 a turn"""
        sg = lambda v: v - 0x10000 if v & 0x8000 else v
        sl = lambda small, big: w16(self.rom, 0x0036A4 + ((((small << 16) // big) & 0xFFFF) >> 8) * 2)
        if sg(dx) >= 0:
            if dx == 0: return 0xC000 if sg(dy) < 0 else 0x4000 if dy else 0
            if dy == 0: return 0
            if sg(dy) >= 0:
                return sl(dy, dx) if dy < dx else 0x2000 if dy == dx else (0x4000 - sl(dx, dy)) & 0xFFFF
            dy = -dy & 0xFFFF
            return -sl(dy, dx) & 0xFFFF if dy < dx else 0xE000 if dy == dx else (0xC000 + sl(dx, dy)) & 0xFFFF
        dx = -dx & 0xFFFF
        if dy == 0: return 0x8000
        if sg(dy) >= 0:
            return (0x8000 - sl(dy, dx)) & 0xFFFF if dy < dx else 0x6000 if dy == dx else (0x4000 + sl(dx, dy)) & 0xFFFF
        dy = -dy & 0xFFFF
        return (0x8000 + sl(dy, dx)) & 0xFFFF if dy < dx else 0xA000 if dy == dx else (0xC000 - sl(dx, dy)) & 0xFFFF

    def force1_blade(self, ram, regs):
        """Force1Blade's own (bosses2_seven.c), the blade at a5, its orders at $C9DE, the aim's
        angle from part 4's place as it is at entry"""
        o, f = regs[13] & 0xFFFF, ram[0xC9DE]
        s32 = lambda v: v - (1 << 32) if v & 0x80000000 else v
        l32 = lambda a: w16(ram, a) << 16 | w16(ram, a + 2)
        def held():
            c = 138 + (38 if f & 1 else 36) + 16
            b6 = w16(ram, o + 0xB6)
            if f & 1:
                if b6 == 0x140: return c + 10 + 16
                return c + 12 + 104 + 16 + (12 if ((b6 + 8) & 0x1F8) == 0x140 else 10) + 16
            return c + 10 + 16 if b6 == 0x100 else c + 12 + 104 + 16
        if f & 2:
            if not f & 0x10: c = 58 + held()
            else: c = 196 + (10 if w16(ram, o + 0x54) else 30) + 26
            return c + c // 64
        if f & 0x20:
            c = 132 + held()
            return c + c // 64
        c = 56 + 40 + (10 if (w16(ram, o + 0x56) + 0x20) & 0x1E0 else 36)
        t = (w16(ram, o + 0x5C) - 1) & 0xFFFF
        c += 36 + (8 + 20 + 10 if t == 0 else 10 + 8 + 16 if t & 0x8000 else 20) + 18
        if f & 0x80:
            c += 78
            dx = (w16(ram, 0xCB10) - w16(ram, o + 0x1F0)) & 0xFFFF
            dy = (w16(ram, 0xCB14) - w16(ram, o + 0x1F4)) & 0xFFFF
            a = (self.atan2(dx, dy) >> 7) & 0x1FE
        else:
            c += 62
            a = w16(ram, o + 0x23C)
        sg = lambda v: v - 0x10000 if v & 0x8000 else v
        cs, sn = sg(w16(self.rom, 0x1B514 - 0x80 + a)), sg(w16(self.rom, 0x1B514 + a))
        c += 88 + 4 + 16
        for v, at, tail in ((cs, o + 0x1FC, 10), (sn, o + 0x1F8, 0)):
            b = v << 3
            m = s32((l32(at) + v) & 0xFFFFFFFF)
            if b >= 0:
                c += 8 + 24 + (10 if m < 0 else 8 + 18 + (8 + 16 + tail if b < m else 10))
            else:
                c += 10 + 24 + (10 if m >= 0 else 8 + 18 + (8 + 16 if b >= m else 10))
        return c + c // 64

    def player_standing(self, ram, regs):
        """PlayerStanding's own (player_states.c), with the looks, the dash's start and the walks
        it runs inline (PlayerFire's to its jmp (a0)), the pad as at entry, on the floor (PlayerFloor's
        bit 0 of +6 is not in the RAM at entry, the fall off, rare, is taken as standing)"""
        o, sy = regs[13] & 0xFFFF, self.syms
        b = lambda a, n: ram[a & 0xFFFF] >> n & 1
        p69, e = ram[o + 0x69], ram[o + 0xE]
        c = 18 + 4 + 18 + 16 + 12 + 18 + 18
        if ram[o + 0x6A] & 0x40 and not p69 & 2 and w16(ram, sy['v_weaponCooldown']) & 0x8000:
            return (lambda c: c + c // 64)(c + 10 + 16)
        c += 8 + 18
        if ram[o + 0x6A] & 0x20: return (lambda c: c + c // 64)(c + 10 + 16)
        c += 8 + 16
        if b(sy['v_fireFlags'] + 1, 0):
            c += 10 + 18 + 16 + 20 + 80 + 24 + 16 + (10 if e & 8 else 32) + 16
            return c + c // 64
        c += 12 + 16
        mode = w16(ram, sy['v_shotMode'])
        def walk():
            if not p69 & 0x10: return 116
            if mode: return 60
            k = 62
            if p69 & 8: return k + 24 + (90 if e & 8 else 112)
            k += 26
            if not p69 & 4: return k + 100
            return k + 28 + (102 if e & 8 else 90)
        if not p69 & 0x10 or not mode:
            c += (28 if p69 & 0x10 else 10) + 16
            if p69 & 2: return (lambda c: c + c // 64)(c + 10)
            c += 28
            if p69 & 4: c += 10 + walk(); return c + c // 64
            c += 28
            if p69 & 8: c += 10 + walk(); return c + c // 64
            c += 12
        else:
            c += 30
        c += 16
        if not p69 & 0x10:
            c += 10 + 92
            return c + c // 64
        c += 22 + (74 if mode else 76)
        c += 28 + (20 if e & 0x10 else 10) + 134
        slot = sy['v_weaponSlots'] + w16(ram, sy['v_weaponSlot'])
        c += 80 + (12 if e & 8 else 10) + 74 + (28 if w16(ram, slot + 0x10) else 10) + 50
        to = 0x017F3A + w16(self.rom, 0x017F24 + w16(ram, sy['v_weaponState']))
        if to not in [sy[n] for n in ('FireBuster', 'FireLancer', 'FireFlame', 'FireRanger', 'FireSword', 'FireForce')]:
            c += 16
        return c + c // 64

    def air_course(self, ram, o, c, rising, fall):
        """PlayerAirborne's code from loc_15D3A (rising) or loc_15D1E (falling) on, its ends run
        inline (player_states.c air_rising, air_falling, air_control and the ends they reach), the
        terrain's outcome (+6) from the call's changes, the speed x as at entry (a wall met inside
        may change it)"""
        sy = self.syms
        fin = {}
        d = self.diff
        for k in range(0, len(d), 4):
            fin[d[k] | d[k + 1] << 8] = d[k + 3]
        p69, e, f6 = ram[o + 0x69], ram[o + 0xE], fin.get((o + 6) & 0xFFFF, 0)   # (PlayerFrame clears +6 before the state runs, its own write, not in the RAM)
        if rising:
            c += 16 + 18 + 4 + 16
            if f6 & 2:
                return c + 10 + 16 + 16 + 16 + 20 + 48 + 8 + 20 + 10
            c += 12 + 16
            if f6 & 4:
                c += 8 + 16
                if p69 & 1:
                    return c + 10 + 20 + 16 + 24 + 24 + 16 + 16 + 16
                c += 12
            else:
                c += 10
        else:
            c += 12
            if not w16(ram, o + 0x4A) & 0x8000:
                c += 8 + 16 + 10
            else:
                c += 10 + 18 + 16
                if f6 & 1:
                    return c + 10 + 16 + 16 + 64 + 8 + 20 + 10
                c += 12 + 10
        c += 16
        if ram[sy['v_fireFlags']] & 1:
            return c + 10 + 18 + 16 + 20 + 48 + 48 + 16 + (10 if e & 8 else 32) + 16 + 16
        c += 12 + 16
        if ram[o + 0x6A] & 0x20:
            c += 8 + 16
            if not p69 & 2:
                c += 8 + 12
                if not fall[1]:
                    c += 8 + 10 + 20 + 16 + 16 + 16 + 12 + 16 + 24 + 32 + 16 + 16 + 16 + 8 + 4 + 20 + 8 + 20 + 10
                    c += 8 + 12 + 4 + 4 + 16 + (30 if e & 8 else 22) + 3 * (24 + 18 + 8) + 10 + 10 + 14 + 16
                    return c
            else:
                c += 10 + 12
                if not fall[0]:
                    c += 8 + 10 + 16 + 16 + 20 + 16 + 16 + 16 + 16 + 16 + 24 + 24 + 16
                    if p69 & 4: c += 10 + 24 + 20 + 10
                    elif p69 & 8: c += 8 + 16 + 10 + 24 + 20
                    else: c += 8 + 16 + 8 + 16 + (10 + 24 + 20 if e & 8 else 8 + 24 + 20 + 10)
                    c += 12
                    if not w16(ram, sy['v_healthLost']) and not ram[sy['v_playerAction'] + 1] & 0x80:
                        return c + 8 + 16 + 8 + 18 + 24 + 16 + 4 + 16
                    return c + (10 if w16(ram, sy['v_healthLost']) else 8 + 16 + 10) + 8 + 20 + 24 + 16 + 4 + 16
        c += 10 + 12
        a52 = w16(ram, o + 0x52)
        if not a52:
            c += 8 + 16
            if p69 & 0x10:
                c += 10
                v = w16(ram, o + 0x18) << 16 | w16(ram, o + 0x1A)
                sv = v - (1 << 32) if v & 0x80000000 else v
                left = p69 & 4
                right = not left and p69 & 8
                c += 16 + (8 if left else 10 + 16 + (8 if right else 10))
                if not left and not right:
                    c += 16
                    if sv < 0: right = True; c += 10
                    elif v: left = True; c += 8 + 10
                    else: c += 8 + 8
                if left:
                    lim = 0xFFFD4000 if e & 8 else 0xFFFC8000
                    c += 12 + 16 + (8 + 12 if e & 8 else 10) + 16
                    c += 10 + 16 + 10 if sv >= 0 else 8 + 6 + (10 + 16 + 10 if not (v - lim) & 0x80000000 else 8 + 4 + 10)
                elif right:
                    lim = 0x38000 if e & 8 else 0x2C000
                    c += 12 + 16 + (10 if e & 8 else 8 + 12) + 16
                    c += 10 + 16 + 10 if sv < 0 else 8 + 6 + (10 + 16 + 10 if (v - lim) & 0x80000000 else 8 + 4 + 10)
                c += 16 + 18 + 12 + 4 + 4 + 10 + 8 + 4
                c += 8 + 4 + 16 + (20 if e & 0x10 else 10) + 134
                slot = sy['v_weaponSlots'] + w16(ram, sy['v_weaponSlot'])
                c += 80 + (12 if e & 8 else 10) + 74 + (28 if w16(ram, slot + 0x10) else 10) + 50
                to = 0x017F3A + w16(self.rom, 0x017F24 + w16(ram, sy['v_weaponState']))
                if to not in [sy[n] for n in ('FireBuster', 'FireLancer', 'FireFlame', 'FireRanger', 'FireSword', 'FireForce')]:
                    c += 16
                return c
            c += 12
        else:
            c += 10
        c += 18
        if a52:
            c += 8 + 12 + 10 + 18 + 12
            return c + (10 if not (a52 + 2) & 0xFFFF else 12 + 16)
        return c + 8 + 12 + 12 + 18 + 18 + 4 + 4 + 10

    def player_airborne(self, ram, regs):
        """the 68000's instruction times of PlayerAirborne (player_states.c), the object at a5,
        reached from PlayerKnockedBack (bra.w) its own writes (+$48 negative, both fall flags) are
        not yet in the RAM, they are applied here"""
        o = regs[13] & 0xFFFF
        sy = self.syms
        if self.parent == sy['PlayerKnockedBack']:
            ram = bytearray(ram)
            for a, v in ((o + 0x48, 0xFF), (o + 0x49, 0xFF), (sy['v_fallFlags'], 1), (sy['v_fallFlags'] + 1, 1)):
                ram[a] = v
        fall = (ram[sy['v_fallFlags']], ram[sy['v_fallFlags'] + 1])
        held = ram[o + 0x69] & 0x20
        c = 20 + 16 + (10 if held else 8 + 16) + 12
        h48 = w16(ram, o + 0x48) if held else 0xFFFF
        s1c = w16(ram, o + 0x1C) << 16 | w16(ram, o + 0x1E)
        if not h48 & 0x8000:
            c += 8 + 16 + 16
            if s1c & 0x80000000:
                c = self.air_course(ram, o, c + 10, True, fall)
                return c + c // 64
            c += 8 + 10
            if s1c:
                c = self.air_course(ram, o, c, False, fall)
                return c + c // 64
        else:
            c += 10
        c += 32 + 18 + 4 + 12
        c = self.air_course(ram, o, c + 10, True, fall) if (s1c + 0x8800) & 0x80000000 else self.air_course(ram, o, c + 8, False, fall)
        return c + c // 64

    def player_falling_back(self, ram, regs):
        """the 68000's instruction times of PlayerFallingBack (player_states.c), its own, then
        PlayerAirborne's code from loc_15D12, reached from PlayerFellOffScreen (the way back)
        that routine's set-up is not yet in the RAM, it is applied here"""
        o = regs[13] & 0xFFFF
        sy = self.syms
        if self.parent == sy['PlayerFellOffScreen']:
            ram = bytearray(ram)
            for a, v in ((o + 0x1C, 0xFF), (o + 0x1D, 0xF7), (o + 0x1E, 0), (o + 0x1F, 0), (o + 0x48, 0), (o + 0x49, 0),
                         (o + 0x4A, 0), (o + 0x4B, 0), (o + 0x52, 0xFF), (o + 0x53, 0x80), (o + 0xE, ram[o + 0x4C])):
                ram[a] = v
        fall = (ram[sy['v_fallFlags']], ram[sy['v_fallFlags'] + 1])
        s1c = ((w16(ram, o + 0x1C) << 16 | w16(ram, o + 0x1E)) + 0x3000) & 0xFFFFFFFF
        c = 20 + 32
        if s1c & 0x80000000:
            c += 10
        else:
            c += 12 + 16 + 16 + 10
            fall = (0, 0)
        c += 18 + 4 + 12
        c = self.air_course(ram, o, c + 10, True, fall) if s1c & 0x80000000 else self.air_course(ram, o, c + 8, False, fall)
        return c + c // 64

    def player_flying(self, ram, regs):
        """the 68000's instruction times of PlayerFlying (player_states.c), the object at a5, the
        ends it runs inline (the landings, the dash's starts, the fall, the looks, PlayerFire's to
        its jmp (a0)), the terrain's outcome (+6) from the call's changes"""
        o = regs[13] & 0xFFFF
        sy = self.syms
        fin = {}
        d = self.diff
        for k in range(0, len(d), 4):
            fin[d[k] | d[k + 1] << 8] = d[k + 3]
        p69, p6a, e, f6 = ram[o + 0x69], ram[o + 0x6A], ram[o + 0xE], fin.get((o + 6) & 0xFFFF, 0)
        c = 20 + 20 + 18 + 4 + 16 + 18 + 16
        if f6 & 1:
            c += 10 + 16 + 16 + 64 + 8 + 20 + 10
            return c + c // 64
        c += 12 + 16 + 18 + 16
        if f6 & 2:
            c += 10 + 16 + 16 + 16 + 20 + 48 + 8 + 20 + 10
            return c + c // 64
        c += 12 + 18
        if p6a & 0x40 and not p69 & 2 and w16(ram, sy['v_weaponCooldown']) & 0x8000:
            c += 10 + 16
            return c + c // 64
        c += 12 + 16
        if ram[sy['v_fireFlags']] & 1:
            c += 10 + 18 + 16 + 20 + 48 + 48 + 16 + (10 if e & 8 else 32) + 16 + 16
            return c + c // 64
        c += 12 + 16
        if p6a & 0x20:
            c += 8 + 12
            if not ram[sy['v_fallFlags']]:
                c += 8 + 16
                if p69 & 2:
                    c += 10 + 16 + 16 + 20 + 16 + 16 + 16 + 16 + 16 + 24 + 24 + 16
                    if p69 & 4: c += 10 + 24 + 20 + 10
                    elif p69 & 8: c += 8 + 16 + 10 + 24 + 20
                    else: c += 8 + 16 + 8 + 16 + (10 + 24 + 20 if e & 8 else 8 + 24 + 20 + 10)
                    c += 12
                    if not w16(ram, sy['v_healthLost']) and not ram[sy['v_playerAction'] + 1] & 0x80:
                        c += 8 + 16 + 8 + 18 + 24 + 16 + 4 + 16
                    else:
                        c += (10 if w16(ram, sy['v_healthLost']) else 8 + 16 + 10) + 8 + 20 + 24 + 16 + 4 + 16
                    return c + c // 64
                c += 12
            else:
                c += 10
            c += 24 + 10 + 16 + 10 + 20 + 16 + 20 + 32 + 16 + 16 + 16
            return c + c // 64
        c += 10 + 12 + 16 + (10 if ram[sy['v_gameFrames'] + 1] & 1 else 8 + 12) + 16
        if p69 & 0x10:
            c += 10 + 12 + 4 + 4 + 8 + 4 + 10
            c += 8 + 4 + 16 + (20 if e & 0x10 else 10) + 134
            slot = sy['v_weaponSlots'] + w16(ram, sy['v_weaponSlot'])
            c += 80 + (12 if e & 8 else 10) + 74 + (28 if w16(ram, slot + 0x10) else 10) + 50
            to = 0x017F3A + w16(self.rom, 0x017F24 + w16(ram, sy['v_weaponState']))
            if to not in [sy[n] for n in ('FireBuster', 'FireLancer', 'FireFlame', 'FireRanger', 'FireSword', 'FireForce')]:
                c += 16
        else:
            c += 12 + 18 + 12 + 4 + 4 + 10
        return c + c // 64

    def shot_knock(self, ram, regs):
        """ShotKnock's own (player_shots.c), the shot at a5"""
        o = regs[13] & 0xFFFF
        if ram[o + 0x22] & 0x80: c = 30 + 164 + 32
        elif not ram[o + 0x23] & 0x40:
            c = 58 + 16 + (26 if not (w16(ram, o + 0x5E) - 1) & 0x8000 else 8 + 16 + 84 + 24)
        elif ram[o + 0x23] & 0x10: c = 86 + 88 + 172 + 12
        else: c = 84 + 164 + 32
        return c + c // 64

    def force1_blade_draw(self, ram, regs):
        """Force1BladeDraw's own on the oracle, moveq, jmp, and MetaUpdateD3 (no routine of its
        own), MetaPlaceFrom's loop over the 5 parts from a5+$60 with the mirror d3, then the
        screen loop over 6"""
        o = regs[13] & 0xFFFF
        r = list(regs)
        r[12], r[7] = (o + 0x60) & 0xFFFF, 4
        saved = w16(ram, o + 0x54)
        ram[o + 0x54], ram[o + 0x55] = (regs[3] >> 8) & 0xFF, regs[3] & 0xFF
        place = self.meta_place_from(ram, r)
        ram[o + 0x54], ram[o + 0x55] = saved >> 8, saved & 0xFF
        place -= (place - (place // 65)) // 64 if False else 0
        c = 4 + 12 + 92 + 6 * 74 + 4 + 16 + 68 + 4
        return place - (76 + (76 // 64)) + c + c // 64

    @staticmethod
    def viper_art(ram, regs, head):
        """a pass of HoneyviperHeadArt or HoneyviperSegmentArts (enemies_honeyviper.c), the part at
        a0, the head at a5, d7 the passes left"""
        o, obj = regs[8] & 0xFFFF, regs[13] & 0xFFFF
        a = (w16(ram, o + 0x56) + w16(ram, obj + 0x5A)) & 0x1FE
        sa = a - 0x10000 if a & 0x8000 else a
        c = 60
        if head:
            c += 28 if sa >= 0x100 else 10
            c += 28
        c += 10 if sa >= 0x180 else 26 if sa < 0x80 else 44
        c += 8 + 8 + (14 if head else 12) + 30 + 8 + (10 if regs[7] & 0xFFFF else 14 + 16)
        return c + c // 64

    @staticmethod
    def terrain_at(ram, regs):
        """the 68000's instruction times of TerrainAt (player_terrain.c), the object at a5, the
        offsets d0/d1, the map's origin from the camera d7"""
        obj, less = regs[13] & 0xFFFF, regs[7] & 0xFFFF
        x = (regs[0] + w16(ram, obj + 0x10)) & 0xFFFF
        y = (regs[1] + w16(ram, obj + 0x14)) & 0xFFFF
        if (y - 0xA0) & 0x8000:
            c = 12 + 12 + 8 + 8 + 4 + 4 + 16
        else:
            sx = (x - less + w16(ram, 0xA900)) & 0xFFFF
            sx = sx - 0x10000 if sx & 0x8000 else sx
            cell = (sx >> 2) & 0x7E
            cell = (cell + ((((y - less - w16(ram, 0xA904)) & 0xFFFF) << 4) & 0x1F80)) & 0xFFFF
            word = w16(ram, cell)
            kind = ram[0x7800 + (word & 0x7FF)] & 0xFE
            c = 174
            if kind:
                c += 8 + 10 + (12 if word & 0x800 else 10) + 10 + (16 if word & 0x1000 else 10)
            else:
                c += 10
            c += 16
        return c + c // 64

    def message_dispatch(self, ram, regs):
        """the 68000's instruction times of MessageDispatch (frontend_message.c), to its state's jmp"""
        if ram[self.syms['v_paletteOff']] & 0x80:
            c = 12 + 8 + 16
        elif not w16(ram, self.syms['v_stageTimer']):
            c = 12 + 10 + 12 + 10 + 16
        else:
            c = 12 + 10 + 12 + 8 + 16 + (10 if ram[0x80A8] & 1 else 8 + 12 + 8 + 12) + 12 + 14 + 16 + 8
        return c + c // 64

    def hud_sprites(self, ram, regs):
        """the 68000's instruction times of HudSprites (stages_hud.c), to its jmp DrawSpriteList"""
        y = self.syms
        hud = (w16(ram, y['v_vblankCount']) + 1) & 0xFF   # (v_hudFlags is the count's low byte, GameFrame's own code counted it)
        bit = lambda a, b: (hud if a == 'v_hudFlags' else ram[y[a]]) >> b & 1
        c = 8 + 8 + 12
        if ram[y['v_pauseFlags']] < 0x80:
            c += 10
        elif not bit('v_pauseFlags', 0):
            c += 12 + 16 + 10
        elif bit('v_padHeld', 4):
            c += 12 + 16 + 12 + 16 + 10
        else:
            c += 12 + 16 + 12 + 16 + 12 + 12
            slow = w16(ram, y['v_slowdown'])
            if not w16(ram, 0xFF0E):
                c += 8 + 16
                more = True
                if bit('v_padPressed', 2):
                    c += 8 + 16
                    slow = (slow - 1) & 0xFFFF
                    if not slow & 0x8000:
                        more = False
                        c += 10
                    else:
                        slow = 0
                        c += 8 + 16
                else:
                    c += 10
                if more:
                    c += 16
                    if bit('v_padPressed', 3):
                        c += 8 + 16 + 16
                        slow = (slow + 1) & 0xFFFF
                        if not (slow - 4) & 0x8000:
                            slow = 3
                            c += 8 + 16
                        else:
                            c += 10
                    else:
                        c += 10
            else:
                c += 10
            c += 16
            if not bit('v_hudFlags', 1):
                c += 12 + 8 * 12 + 10
            elif w16(ram, 0xFF0E):
                c += 10 + 12 + 10
            else:
                c += 10 + 12 + 8 + 8 + 8 + 3 * 12 + 12 + 8 + 4
                n = ((slow & 3) - 1) & 0xFFFF
                c += 10 if n & 0x8000 else 8
                x = 0x12C
                while not n & 0x8000:
                    c += 8 + 3 * 12
                    if x == 0x13C:
                        break
                    c += 4 + (10 if (n - 1) & 0x8000 else 8)
                    n = (n - 1) & 0xFFFF
                    x += 8
        c += 3 * 12 + 16
        if bit('v_hudFlags', 0):
            c += 10 + 12 + 10
        elif ram[y['v_messageOn']]:
            c += 8 + 12 + 8 + 12 + 10
        else:
            c += 8 + 12 + 10 + 8 + 4 + 12 + 18
        c += 12 + 12 + 8 + 12 + 12
        if not w16(ram, y['v_hudStrip']):
            c += 10
        elif w16(ram, y['v_hudStripX']) & 0x8000:
            c += 8 + 12 + 8 + 16 + 16 + 10
        else:
            c += 8 + 12 + 10 + 8 + 8 + 8 + 12 + 4 + 6 * (4 * 8 + 8 + 10) + 4
        c += 12 + 12
        return c + c // 64

    def stage_flow_b(self, ram, regs):
        """the 68000's instruction times of StageFlowB (stages_flow.c), to its step's jmp"""
        c = 16
        if not (w16(ram, self.syms['v_stageStep']) - 0x40) & 0x8000:
            c += 10
        elif ram[0xA001] & 1:
            c += 8 + 16 + 10
        else:
            c += 8 + 16 + 8 + 8 + 4 + 7 * 12 + 12 + 12 + 20
        c += 12 + 14 + 16 + 8
        return c + c // 64

    def stage_mode(self, ram, regs):
        """the 68000's instruction times of StageMode's own code (frontend_stage.c), the debug
        colours off and no fade ending (FadeStep's bits are set inside the call)"""
        c = 6 * 18 + 16 * 20 + 13 * 22 + 20 + 10 + 20 + 10 + 12
        if ram[self.syms['v_pauseFlags']] & 0x80:
            c += 10
        else:
            c += 8 + 16 + 16 + (8 + 16 + 8 + 10 if (w16(ram, 0x813C) - 1) & 0x8000 else 10 + 8) + 12
        c += 12 + 16 + 12 + 12 + 10 + 16
        return c + c // 64

    def blink_timed(self, ram, regs):
        """the 68000's instruction times of BlinkTimed (frontend_combat.c), the object at a5"""
        obj = regs[13] & 0xFFFF
        if (w16(ram, (obj + 0x48) & 0xFFFF) - 1) & 0x8000:
            c = 16 + 8 + 20 + 16
        else:
            c = 16 + 10 + 20 + 12 + 8 + 12 + 4
            c += 10 + 16 if (w16(ram, self.syms['v_gameFrames']) & 1) ^ w16(ram, (obj + 0x4A) & 0xFFFF) else 8 + 20 + 16
        return c + c // 64

    def force1_script(self, ram, regs):
        """the 68000's instruction times of Force1Script (bosses2_seven.c), the script at a1, the
        object at a5 (Force1Tween and AnglesStep theirs)"""
        script, obj = regs[9], regs[13] & 0xFFFF
        rd = lambda o: w16(ram, (obj + o) & 0xFFFF)
        c = 16 + 12
        if rd(0xC) & 0x8000:
            c += 8
            at = rd(0x58)
            while True:
                c += 12
                if at & 0x8000:
                    c += 10 + 8 + 8 + 16
                    return c + c // 64
                c += 12 + 18
                a = (script + (at - 0x10000 if at & 0x8000 else at)) & 0xFFFFFF
                if self.rom[a] == 0x80:
                    c += 8 + 22 + 16 + 10
                    at = (at + 2) & 0xFFFF
                    continue
                d3 = w16(self.rom, a)
                c += 10 + 14 + 8
                if d3 == 0xFFFE:
                    c += 8 + 12 + 10 + 8 + 8 + 16
                    return c + c // 64
                c += 10 + 8
                if d3 == 0xFFFF:
                    c += 8 + 16 + 16 + 10
                    at = 0
                    continue
                c += 10 + 12 + 8 + 14 + 4 + 18 + 4 + 18 + 4 + 12 + 12 + 16 + 16 + 12
                if d3 & 0x8000:
                    c += 10 + 8 + 8 + 16
                    return c + c // 64
                c += 8
                break
        else:
            c += 10
        c += 16 + 8 + 4 + 20 + 8 + 8 + 16
        return c + c // 64

    def force1_ghost(self, ram, regs):
        """the 68000's instruction times of Force1Ghost (bosses2_seven.c) and of SpawnGhost, which
        it jumps to (FreeSlot28Down its own)"""
        if ram[(self.syms['v_gameFrames'] + 1) & 0xFFFF] & 1:
            c = 8 + 4 + 16 + 10 + 16
            return c + c // 64
        c = 8 + 4 + 16 + 8 + 20
        if not any(not w16(ram, (0xD9A0 - 0x60 * k) & 0xFFFF) for k in range(28)):
            c += 8 + 16
            return c + c // 64
        c += 10 + 4 + 12 + 12 + 8 + 12 + 12 + 8 + 4 + 12 + 20 + 20 + 20 + 12 + 12 + 12 + 16
        c += 10 + 28 + 16 if ram[0xCCE2] & 0x40 else 8 + 20 + 20 + 16
        return c + c // 64

    def draw_weapon_line(self, ram, regs):
        """the 68000's instruction times of DrawWeaponLine (stages_hud.c, the weapon's line, its
        hit percentage, the rest blank, the DMA record, HudDigits its own)"""
        sy = self.syms
        ammo = (sy['v_ammo'] + w16(ram, sy['v_weaponSlot'])) & 0xFFFF
        pads = ram[0xFF30]
        to = 0x8510
        c = 8 + 4 + 12 + 8 + 4 + 16
        if pads & 0x20:
            c += 8 + 8 + 5 * 8 + 10
            to += 10
        else:
            c += 10 + 16
            if pads & 2:
                c += 8 + 8 + 8 + 22 + 8 + 4 + 18 + 12 + 12 + 8 + 22 + 8 + 4 + 18 + 10
                to += 8 + 2 + 8                  # HudDigits, 2 bytes, 4 digits each
            else:
                n = w16(ram, ammo + 8)
                c += 10 + 8 + 12 + 8 + 4
                while True:
                    n = (n - 0xFA) & 0xFFFF
                    c += 4
                    if n & 0x8000:
                        break
                    c += 8 + 12 + 10
                    to += 2
                c += 10 + 8
                n = w16(ram, ammo)
                if n:
                    n = (n + 0x7C) & 0xFFFF
                    c += 8 + 8 + 8 + 4
                    while True:
                        n = (n - 0xFA) & 0xFFFF
                        c += 4
                        if n & 0x8000:
                            break
                        c += 8 + 12 + 10
                    c += 10 + 8
                    c += 10 if (n - 0xFF83) & 0x8000 else 8 + 8 + 4 + 8
                else:
                    c += 10
            c += 16
            if (w16(ram, sy['v_hitTimer']) - 1) & 0x8000:
                c += 8 + 16 + 10
            else:
                c += 10 + 136
                to += 8
        k = ((((0x8538 - to) & 0xFFFF) >> 1) - 1) & 0xFFFF
        c += 34 if k & 0x8000 else 40 + 18 * k + 22
        c += 116
        return c + c // 64

    @staticmethod
    def hscroll_plane(ram, regs):
        """the 68000's instruction times of HScrollPlane (stages_scroll.c), d5 the flags, d3 the
        mode, d1 the shake"""
        flags, mode, shake = regs[5] & 0xFF, regs[3] & 0xFF, regs[1] & 0xFFFF
        if flags & 4:
            c = 10 + 10 + 8 + 10 + 8 + 27 * 12 + 16 if mode == 2 else 10 + 10 + 8 + 12 + 8 + 7 * 388 + 6 * 10 + 14 + 16
        elif flags & 0x10:
            c = 10 + 12 + 10 + 10 + 8 + 4 + 8
            if mode == 2:
                c += 10 + 4 + 24 * 20 + 16
            else:
                neg = shake & 0x8000
                c += 8 + 4 + 8 + 4 + (10 if neg else 12) + 8 + 8 + 0xC0 * 30 + 4 + 12 + ((shake if neg else 0) + 1) * 26 + 4 + 16
        else:
            c = 10 + 12 + 10 + 12 + 10 + (10 + 16 if flags & 1 else 8 + 8 + 16)
        return c + c // 64

    def sound_freq(self, ram, regs):
        """the 68000's instruction times of SoundFreq (sound.c), the track at a5 (to the note off's
        bra.w on $83)"""
        t = regs[13] & 0xFFFF
        env = ram[t + 10] & 0x7F
        c = 4 + 12 + 8 + 10
        if env:
            table = w16(self.rom, 0x084CC8 + 4 * (env - 1)) << 16 | w16(self.rom, 0x084CC8 + 4 * (env - 1) + 2)
            rd8 = lambda x: ram[x & 0xFFFF] if x >= 0xFF0000 else self.rom[x]
            c, pos, scale = 72, ram[t + 38], ram[t + 3]
            for _ in range(64):
                c += 4 + 12 + 16 + 14
                v = rd8(table + pos); p0 = pos; pos = (pos + 1) & 0xFF
                if not v & 0x80:
                    c += 10
                else:
                    k = {0x80: 0, 0x81: 1, 0x83: 2, 0x82: 3, 0x84: 4}.get(v, 5)
                    c += 8 + 16 * k + (18 if k < 5 else 0)
                if v == 0x80: c += 26; pos = 0; continue
                if v == 0x81: c += 26; pos = (pos - 2) & 0xFF; continue
                if v == 0x83:
                    c += 16 + 12 + (10 if ram[t + 1] & 0x80 else 8) + 10
                    return c + c // 64
                if v == 0x82: c += 32; pos = rd8(table + p0 + 1); continue
                if v == 0x84: c += 56; scale = (scale + rd8(table + p0 + 1)) & 0xFF; pos = (pos + 1) & 0xFF; continue
                src = (scale - 256 if scale & 0x80 else scale) & 0xFFFF
                c += 4 + 12 + 4 + 38 + 2 * bin(src).count('1')
                break
            c -= 0
        c += 12 + 4 + 4 + 12 + 12 + (8 + 12 if ram[t + 10] & 0x80 else 10) + 16
        return c + c // 64

    def load_voice(self, ram, regs):
        """the 68000's instruction times of SoundLoadVoice (sound.c), the track at a5, the voice d0
        of the table at a1, FM 6 as if the Z80 plays a sample (the pan handed over)"""
        t, voice, table = regs[13] & 0xFFFF, regs[0] & 0xFFFF, regs[9] & 0xFFFFFF
        rd8 = lambda x: ram[x & 0xFFFF] if x >= 0xFF0000 else self.rom[x]
        if voice - 1 >= 0 and voice < 0x8000:
            c = 4 + 8 + 8 + voice * 8 + (voice - 1) * 10 + 14; table += voice * 25
        else:
            c = 4 + 10
        algo = rd8(table)
        carriers = self.rom[0x083A86 + (algo & 7)]
        c += 50 + 12 + 20 * 34 + 19 * 10 + 14 + 38
        for i in range(4):
            c += 24 + (12 if carriers >> i & 1 else 10) + 18 + (10 if i < 3 else 14)
        if ram[t + 1] == 6:
            c += 16 + 12 + 14 + 12 + 34 + 52 + 17 + 12 + 25 + 40 + 10 + 16
        else:
            c += 16 + 10 + 12 + 8 + 18 + 16
        return c + c // 64

    @staticmethod
    def tint_colour(ram, regs):
        """the 68000's instruction times of TintColour (ui_math.c), the colour d6, the components
        d0's bits 15-13, the changes d1-d3"""
        col, which = regs[6] & 0xFFFF, regs[0] & 0xFFFF
        c = 20
        for bit, mask, add, over in ((0x8000, 0xE, regs[1], 30), (0x4000, 0xE0, regs[2], 34), (0x2000, 0xE00, regs[3], 34)):
            if not which & bit:
                c += 20
                continue
            v = ((col & mask) + add) & 0xFFFF
            c += 46 + (22 if v & 0x8000 else over if v > mask else 28)
        return c + c // 64

    def tint_list(self, ram, regs):
        """the 68000's instruction times of TintList's own code (ui_palette.c), the list at a2,
        the level d0 (TintLevels' time its own)"""
        rd = lambda x: w16(ram, x & 0xFFFF) if x >= 0xFF0000 else w16(self.rom, x)
        a, lv = regs[10] & 0xFFFFFF, regs[0] & 0xFFFF
        adds = ((lv, 0xE, 30), ((lv << 4) & 0xFFFF, 0xE0, 34), ((lv << 8) & 0xFFFF, 0xE00, 34))
        n = rd(a); a += 2
        c = 18 + 8 + 4 + 16
        for _ in range((n & 0xFFFF) + 1):
            col = w16(ram, (rd(a) + 0x80) & 0xFFFF); a += 2
            c += 36 + 28 + 28 + 30
            for add, mask, over in adds:
                v = ((col & mask) + add) & 0xFFFF
                c += 22 if v & 0x8000 else over if v > mask else 28
        return c + c // 64

    def health_pickup(self, ram, regs):
        """the 68000's instruction times of HealthPickup's own code (enemies_pickups.c), the object
        at a5 (a pickup taken, its tail not followed, 120 taken as its mean)"""
        o = regs[13] & 0xFFFF
        t = (w16(ram, o + 0x4A) - 1) & 0xFFFF
        if t & 0x8000:
            return 62
        c = 40 + (10 if not (t - 0x20) & 0x8000 else 8 + 20 + 16 + (10 if ram[self.syms['v_gameFrames'] + 1] & 1 else 28)) + 20
        f = ram[o + 0x22]
        if f & 0x80:
            c += 28
            if not f & 0x10:
                c += 40 + 32 + 120
                return c + c // 64
        c += 10 + 186
        return c + c // 64

    def player_sprites(self, ram, regs):
        """the 68000's instruction times of PlayerSprites (player_move.c), the list at a1 (8-byte
        entries to one with bit 15), the parts at a2 (8 bytes each to one with bit 15)"""
        rd = lambda x: w16(ram, x & 0xFFFF) if x >= 0xFF0000 else w16(self.rom, x)
        a1, a2, c = regs[9] & 0xFFFFFF, regs[10] & 0xFFFFFF, 78
        for _ in range(64):
            w = rd(a1); a1 += 8
            if w & 0x8000:
                c += 190
                break
            c += 102
        for _ in range(64):
            p = rd(a2); a2 += 8
            if p & 0x8000:
                c += 86
                break
            c += 72
        return c + c // 64

    def player_aim(self, ram, regs):
        """the 68000's instruction times of PlayerAim (player.c), the player at $A400"""
        sy, p = self.syms, 0xA400
        if w16(ram, sy['v_inputScript']):
            return 38
        d = ram[p + 0x69]
        if w16(ram, sy['v_shotMode']):
            if not d & 0x10:
                return 97
            c = 48 + 34
        else:
            if not ram[p + 0x6A] & 0x10:
                return 99
            c = 48 + 36
        f = ram[p + 0xE]
        if d & 4:
            c, f, d = c + 60, f & ~8, d & ~8
        elif d & 8:
            c, f, d = c + 70, f | 8, d & ~4
        else:
            c += 40
        d &= 0xF
        c += (36 + (50 if f & 8 else 38)) if not d else 60
        return c + c // 64

    def animate(self, ram, regs):
        """the 68000's instruction times of Animate (sprites.c), the object at a5, the script at
        a4, d3's sign (the frame's RAM, the script read from ROM)"""
        o, a4 = regs[13] & 0xFFFF, regs[12] & 0xFFFFFF
        rd = lambda x: w16(ram, x & 0xFFFF) if x >= 0xFF0000 else w16(self.rom, x)
        t = w16(ram, o + 0xC)
        if t & 0x80:
            c = 54
        elif not t & 0xFF:
            c = 102
        elif regs[3] & 0x80000000:
            c = 96
        elif (t - 1) & 0xFFFF:
            c = 98
        else:
            c = 142 if rd(a4 + 6) else 164
        return c + c // 64

    def floor_far_rows(self, ram, regs):
        """the 68000's instruction times of FloorFarRows (stages_flowd.c) from its RAM in"""
        ph = (w16(ram, 0x8066) << 16 | w16(ram, 0x8068)) + 0xFFF88000 & 0xFFFFFFFF
        d0 = ph >> 16
        c = 76
        if not d0 & 0x8000:
            d0 = (d0 - 0x40) & 0xFFFF
            c += 18 + (20 if not d0 & 0x8000 else 10)
            if not d0 & 0x8000:
                ph = d0 << 16 | ph & 0xFFFF
        else:
            d0 = (d0 + 0x40) & 0xFFFF
            c += 16 + (22 if d0 & 0x8000 else 18)
            if d0 & 0x8000:
                ph = d0 << 16 | ph & 0xFFFF
        dividend = ph - (1 << 32) if ph & 0x80000000 else ph
        c += 16 + self.divs_cycles(dividend, 0x7000, 4) + 4 + 24 + 8 + 16 + 4 + 96 * 34 + 4 + 16 + 24 + 12 + 14 + 4 + 24 * 18 + 4 + 12 + 8 + 16
        return c + c // 64

    def floor_near_rows(self, ram, regs):
        """the 68000's instruction times of FloorNearRows (stages_flowd.c) from its RAM in"""
        depth = w16(ram, 0x9DAA)
        c = 18 + 16 + 4 + 7 * 160 + 6 * 10 + 14 + 32 + 146
        d2 = (32 - (self.sx16(depth) >> 1) + 0x20) & 0xFFFF
        for k in range(23, -1, -1):
            if d2 & 0x8000:
                c += 22
            elif not (d2 - 0x80) & 0x8000:
                c += 32
            else:
                c += 30
            c += 72 + (10 if k else 14)
            d2 = (d2 + 8) & 0xFFFF
        top = w16(ram, 0x9D90)
        if not (top - 0x60) & 0x8000:
            c += 16 + 10 + 16 + 4 + self.divu_cycles(w16(ram, 0x9D90) << 16 | w16(ram, 0x9D92), 0x3000) + 38
        elif not top:
            c += 66
        else:
            c += 16 + 8 + 12 + 10 + 12 + self.divu_cycles(0x6000, top) + 8 + 4 + 24 + 10 + 10
        cut = (depth - 0x20) & 0xFFFF
        a0 = ((cut & 0xFFFE) + 0x8E + 0x9B00) & 0xFFFF
        n = max(0, (0x9C00 - a0) // 2) if a0 < 0x9C00 else 0
        c += 132
        if n < 9:
            c += n * 52 + 20 + 16
        else:
            c += 9 * 52 + 4 + 32 + (n - 9) * 86 + 16 + 16
        return c + c // 64

    @staticmethod
    def sx16(v):
        return v - 0x10000 if v & 0x8000 else v

    @staticmethod
    def divs_cycles(dividend, divisor, ea):
        """the 68000's divs.w time as the oracle's core counts it (player_weapons.c divs_cycles)"""
        if not divisor:
            return ea
        m = 6 + (1 if dividend < 0 else 0)
        ad, av = abs(dividend), abs(divisor)
        if (ad >> 16) >= av:
            return (m + 2) * 2 + ea
        m += 55 + ((-1 if dividend >= 0 else 1) if divisor >= 0 else 0)
        q = ad // av
        for _ in range(15):
            if not q & 0x8000:
                m += 1
            q <<= 1
        return m * 2 + ea

    def weapon_ranger(self, ram, regs):
        """the 68000's instruction times of WeaponRanger (player_weapons.c) from the frame's RAM
        (the slot at a1), a mark's box is taken as drawn when a part is found"""
        syms = self.syms
        slot = regs[9] & 0xFFFF
        g = w16(ram, (slot + 0x10) & 0xFFFF)
        c = 16 + 4 + 12 + (8 + 16 if not g else 10) + 8
        if (g - 0x3E8) & 0xFFFF < 0x8000:
            c += 8 + 4 + 10
        else:
            n = (g - 8) & 0xFFFF
            c += 10 + 4 + (8 + 4 if n >= 0x8000 else 10)
            c += self.divs_cycles(0 if n >= 0x8000 else n, 0x7D, 4) + 10 + 8
        c += 30 + 8 + 4
        for k, a in enumerate((0xC2C0, 0xC380, 0xC440, 0xC500)):
            c += 8 + 8 + (14 if k == 3 else 10) + (10 if w16(ram, a) else 8 + 12 + 16 + 16)
        c += 16 + 12
        n = w16(ram, syms['v_partCount'])
        if n < 0x8000:
            c += 8 + 8
            for k in range(n + 1):
                a = w16(ram, 0x8E80 + 2 * k)
                c += 8 + 16
                if ram[(a + 0x23) & 0xFFFF] & 0x80:
                    c += 10 + 12 + 16
                    if not ram[syms['v_padHeld']] & 0x10:
                        c += 10 + 16 + 4 + 8 + 4 + 8 * (8 + 8 + 8) + 7 * 10 + 14 + 12   # (the shots' slots taken as empty)
                        c += 8 + 8 + 8 + 16 + 10
                    else:
                        c += 12 + 4 + 10
                    c += 16 + 12 + 16 + 12 + 16 + 12 + 16 + 12 + 104 + 88 + 12 * 8 + 5 * 12 + 8 + 12
                    break
                c += 8 + (10 if k < n else 14)
            else:
                c += 16
            return c + c // 64
        c += 10 + 12
        n = w16(ram, syms['v_targetCount'])
        if n >= 0x8000:
            return c + 10 + 16
        c += 8 + 8 + 8 + 12
        least = w16(ram, (w16(ram, 0x8E00) + 0x24) & 0xFFFF)
        for k in range(1, n + 1):
            a = w16(ram, 0x8E00 + 2 * k)
            c += 10 + 8 + 12
            d = (least - w16(ram, (a + 0x24) & 0xFFFF)) & 0xFFFF
            if d == 0:
                c += 10
            elif d >= 0x8000:
                c += 8 + 10
            else:
                c += 8 + 8 + 4 + 12 + 10
                least = w16(ram, (a + 0x24) & 0xFFFF)
        c += 14 + 12 + 16
        return c + c // 64

    def fire_ranger(self, ram, regs):
        """the 68000's instruction times of FireRanger (player_fire.c) from the frame's RAM (the
        weapon's slot at a4), a shot is taken as fired into the first free slot"""
        syms = self.syms
        slot = regs[12] & 0xFFFF
        free = next((k for k in range(8) if not w16(ram, SHOTS + 0x60 * k)), None)
        loop = (8 * (8 + 8 + 8) + 7 * 10 + 14 + 16) if free is None else free * (8 + 8 + 8 + 10) + 8 + 10
        c = 16
        if ram[syms['v_playerAction'] + 1] & 0x80 or not w16(ram, (slot + 0x10) & 0xFFFF):
            c += 10 if ram[syms['v_playerAction'] + 1] & 0x80 else 12 + 12 + 10
            c += 16
            if ram[syms['v_gameFrames'] + 1] & 1:
                return c + 10 + 16
            c += 8 + 8 + 4 + loop
            if free is None:
                return c
            c += 12 + 8 + 4 + 4 + 12 + 8 + 4 + 4 + 12 + 12 + 20
            c += 12 + 24 + 16 + 16 + 16 + 20 + 16 + 12 + 14 + 8 + 12 + 18 + 18 + 10 + 10 + 16 + 18 + 16 + 16
            c += 10 + 16 if ram[syms['v_gameFrames'] + 1] & 2 else 8 + 8 + 20 + 16
            return c + c // 64
        c += 12 + 12 + 12 + 16 + 16 + 16 + 12
        if w16(ram, syms['v_weaponTimer']) < 0x8000:
            return c + 10 + 16
        c += 12 + 16 + 8 + 4 + loop
        if free is None:
            return c + c // 64
        c += 12 + (10 if w16(ram, syms['v_shotMode']) else 8 + 16) + 8 + 12 + (10 if ram[syms['v_difficulty']] else 8 + 8) + 16 + 10
        c += 12 + 16 + 12 + (10 if w16(ram, syms['v_difficulty']) else 8 + 16)
        c += 16 + 16 + 12 + 12 + 16 + 16 + 16 + 16 + 16 + 16 + 12 + 8 + 14 + 14 + 12 + 4 + 10
        c += 8 + 8 + 12 if (SHOTS + 0x60 * free) & 0x20 else 10 + 16
        return c + c // 64

    def dac_track(self, ram, regs):
        """the 68000's instruction times of SoundDacTrack (sound.c), the track at a5, the Z80's
        RAM is not in the records, a sample is taken as started (its writes counted)"""
        t = regs[13] & 0xFFFF
        if ram[t + 0x0E] != 1:
            return 42
        a = (w16(ram, t + 4) << 16 | w16(ram, t + 6)) & 0xFFFFFF
        rd = lambda x: ram[x & 0xFFFF] if x >= 0xFF0000 else self.rom[x]
        c = 64
        b = rd(a); a += 1
        while b >= 0xE0:                                  # (a command, its own time SoundCommand's, only the pan's argument followed)
            c += 42 + 14
            a += 1 if b == 0xE0 else 0
            b = rd(a); a += 1
        c += 30
        note = ram[t + 0x10]
        if b & 0x80:
            note = b
            b = rd(a)
            c += 28 + (46 if b & 0x80 else 28)
        else:
            c += 28
        c += 40
        if note < 0x81:
            c += 26
        else:
            c += 8 + 4 + 12 + 12 + 14 + 20 + 20 + 24 + 8 + 17 + 8 + 17 + 8 + 12 + 8 + 4 + 12 + 7 * 21 + 25 + 52
        return c + c // 64

    def fm_note_freq(self, ram, regs):
        """the 68000's instruction times of SoundFmNoteFreq (sound.c), the track at a5"""
        t = regs[13] & 0xFFFF
        if not w16(ram, t + 0x10):
            c = 52
        else:
            f, c = ram[t], 12 + 10 + 12
            if f & 2:
                c += 26
            elif f & 4:
                c += 12 + 12 + 10 + 16
            else:
                c += 12 + 12 + 12 + 18 + 12
                if not ram[0xF80F]:
                    c += 10 + 98
                elif ram[t + 1] != 2:
                    c += 8 + 16 + 12 + 98
                else:
                    c += 8 + 16 + 10 + 8 + 8 + 12 + (16 if ram[0xF80E] else 10) + 4 + 3 * 108 + 112 + 16
        return c + c // 64

    def psg_note_freq(self, ram, regs):
        """the 68000's instruction times of SoundPsgNoteFreq (sound.c), the track at a5"""
        t = regs[13] & 0xFFFF
        f = ram[t]
        if w16(ram, t + 0x10) & 0x8000:
            c = 52
        elif f & 2:
            c = 12 + 10 + 12 + 10 + 16
        elif f & 4:
            c = 12 + 10 + 12 + 8 + 12 + 10 + 16
        else:
            c = 12 + 10 + 12 + 8 + 12 + 8 + 18 + 12 + 8 + (16 if ram[t + 1] == 0xE0 else 10) + 4 + 8 + 4 + 14 + 8 + 16 + 16 + 16
        return c + c // 64

    def psg_set_volume(self, ram, regs):
        """the 68000's instruction times of SoundPsgSetVolume (sound.c), the track at a5"""
        t = regs[13] & 0xFFFF
        f = ram[t]
        if f & 2:
            c = 38
        elif f & 4:
            c = 58
        else:
            c = 52
            if not f & 0x10:
                c += 8 + 52
            elif not ram[t + 0x13]:
                c += 32 + 52
            elif ram[t + 0x12]:
                c += 52 + 52
            else:
                c += 66
        return c + c // 64

    def player_frame(self, ram, regs):
        """the 68000's instruction times of PlayerFrame's own code (player.c), the path by the RAM
        at its entry (the callees, those reached by a branch too, theirs)"""
        sy, p = self.syms, 0xA400
        sx = lambda v: v - 0x10000 if v & 0x8000 else v
        mode = ram[sy['v_playerMode']]
        if mode & 2:
            c = 78
        elif ram[sy['v_paletteOff']] & 0x80:
            c = 8 + 16 + 12 + 12 + 10 + 12 + (10 if w16(ram, sy['v_freeze']) & 0x8000 else 28) + 16
        else:
            c = 8 + 16 + 12 + 12 + 8 + 20 + 18 + 16 + 16 + 12
            death = sx(w16(ram, sy['v_playerDeath']))
            if death > 0:
                c += 18
            else:
                c += (20 if death else 10) + 12
                if not w16(ram, sy['v_timer']):
                    c += 10
                elif not w16(ram, sy['v_health']):
                    c += 24 + 10
                else:
                    c += 24 + 12 + 16
                    if mode & 1:
                        c += 10
                    elif mode & 4:
                        c += 12 + 16 + 10
                    else:
                        c += 12 + 16 + 12 + 18 + 18 + 20
                        f = ram[p + 0x22]
                        if f & 0x40:
                            c += 8 + 18 + 10
                        elif f & 2:
                            c += 10 + 20 + 8 + 18 + 10
                        else:
                            c += 10 + 20 + 10 + 16
                            if w16(ram, p + 4) == 0x36:
                                c += 10
                            elif w16(ram, p + 0x1C) & 0x8000:
                                c += 8 + 12 + 10
                            elif ram[sy['v_playerAction'] + 1] & 1:
                                c += 8 + 12 + 8 + 16 + 10
                            elif not (w16(ram, p + 0x14) - 0x171) & 0x8000:
                                c += 8 + 12 + 8 + 16 + 8 + 16 + 10
                                return c + c // 64
                            else:
                                c += 8 + 12 + 8 + 16 + 8 + 16 + 12
                            c += 18 + 18
                        c += 18 + 20 + 18 + 18 + 16 + 10 + 152
        return c + c // 64

    @staticmethod
    def free_slots(ram, a, n, pre, more, step=0x60):
        """the 68000's instruction times of one stretch of the free-slot tests (player_utils.c
        slots_from), n slots from a, `more`, the stretch runs on into the next routine (the
        records count that one as a call of its own)"""
        for k in range(n):
            if not w16(ram, (a + step * k) & 0xFFFF):
                c = pre + 28 * k + 34
                return c + c // 64
        c = pre + 28 * n if more else pre + 28 * (n - 1) + 36
        return c + c // 64

    def setup_floor(self, ram, regs):
        """the 68000's instruction times of SetupFloor (frontend_setup.c), its loops by the zoom"""
        def s32(v):
            v &= 0xFFFFFFFF
            return v - (1 << 32) if v & 0x80000000 else v
        z = w16(ram, 0x8130) << 16 | w16(ram, 0x8132)
        c = 16
        if not (w16(ram, 0xA29C) - 0xA) & 0x8000:
            z = (z + 0x18000) & 0xFFFFFFFF
            c += 10 + 32 + 24
            if s32(z - 0x1500000) >= 0:
                z, c = 0xB00000, c + 8 + 24
            else:
                c += 10
        else:
            z = (z - 0x18000) & 0xFFFFFFFF
            c += 8 + 32 + 24
            if s32(z - 0xB00000) < 0:
                z, c = 0x1500000, c + 8 + 24 + 10
            else:
                c += 10
        c += 104 + 97 * 22 + 4 + 70

        def passes(d, end, cells):
            n, c2 = 0, 0
            d1 = d
            d0 = (d - (d >> 1)) & 0xFFFFFFFF
            while True:
                h = d0 >> 16
                if cells:
                    d1 = (d1 & 0xFFFF0000) | (cells[0] if h & 1 else cells[1])
                    c2 += 58 + (34 if h & 1 else 26) + 10
                else:
                    c2 += 120
                d0 = (d0 + d1) & 0xFFFFFFFF
                n += 1
                if s32(d0 - end) >= 0 or n > 4096:
                    return c2 - 2
        c += passes((z - 0xA00000) & 0xFFFFFFFF, 0x600000, None) + 42
        c += passes(z, 0x600000, None) + 32 + 20 * 106 + 4 + 58
        c += passes((z - 0xA00000) & 0xFFFFFFFF, 0xA00000, (0xF, 0xF0)) + 42
        c += passes(z, 0xA00000, (0xE, 0xE0)) + 48
        return c + c // 64

    def draw_text(self, ram, regs):
        """the 68000's instruction times of DrawText (ui_text.c), the string at a0 (to $FF), the
        second row's wrap by d4"""
        a, n = regs[8] & 0xFFFFFF, 0
        while (ram[a & 0xFFFF] if a >= 0xFF0000 else self.rom[a]) != 0xFF and n < 0x400:
            a += 1
            n += 1
        v = ((regs[4] & 0xFFFF) + 0x80) & 0xFFFF
        c = 138 + 92 * n + (8 + 8 if not ((v & 0xDFFF) - 0x5000) & 0x8000 else 10)
        return c + c // 64

    def fire_buster(self, ram, regs):
        """the 68000's instruction times of FireBuster (player_fire.c) from the frame's RAM (the
        weapon's slot at a4), a shot is taken as fired into the first free slot"""
        syms = self.syms
        slot = regs[12] & 0xFFFF
        free = next((k for k in range(8) if not w16(ram, SHOTS + 0x60 * k)), None)
        loop = (8 * (8 + 8 + 8) + 7 * 10 + 14 + 16) if free is None else free * (8 + 8 + 8 + 10) + 8 + 10
        g = w16(ram, (slot + 0x10) & 0xFFFF)
        if not g:                                         # the empty gauge's shot (fire_empty_timed)
            c = 12 + 10 + 16
            if ram[syms['v_gameFrames'] + 1] & 1:
                return c + 10 + 16
            c += 8 + 8 + 4 + loop
            if free is None:
                return c + c // 64
            c += 12 + 8 + 4 + 4 + 12 + 8 + 4 + 4 + 12 + 12 + 20
            c += 12 + 24 + 16 + 16 + 16 + 20 + 16 + 12 + 14 + 8 + 12 + 18 + 18 + 10 + 10 + 16 + 18 + 16 + 16
            c += 10 + 16 if ram[syms['v_gameFrames'] + 1] & 2 else 8 + 8 + 20 + 16
            return c + c // 64
        if w16(ram, syms['v_weaponTimer']) < 0x8000:
            return 62
        c = 12 + 12 + 12 + 8 + 16 + 8 + 4 + loop
        if free is None:
            return c + c // 64
        mode = w16(ram, syms['v_shotMode'])
        c += 16 + 16 + 16 + 12 + (10 if mode else 8 + 16) + 8 + 12 + (10 if ram[syms['v_difficulty']] else 8 + 8) + 16
        g = (g - (0 if mode else 2) - (2 if ram[syms['v_difficulty']] else 1)) & 0xFFFF
        c += 8 + 16 if g & 0x8000 else 10
        c += 12 + 12 + 12 + 24 + 24 + 16 + 16 + 12 + (10 if w16(ram, syms['v_difficulty']) else 8 + 16)
        c += 20 + 16 + 20 + 12 + 14 + 8 + 12 + 18 + 18 + 16 + 16 + 12 + 8 + 16 + 4 + 8 + 12 + 12 + 8 + 20 + 16
        return c + c // 64

    def sound_driver(self, ram, regs):
        """the 68000's instruction times of SoundDriver's own code (sound.c), the dispatch over the
        tracks at $F840 (the paused, started and stopped paths are not followed here)"""
        c = 10 + 16 + 12 + 12 + 18 + 18 + 18 + 16 + (8 + 18 if ram[0xF80A] | ram[0xF80B] | ram[0xF80C] | ram[0xF80D] else 10) + 18
        c += 8 + 8 + (8 + 18 if ram[0xF840] & 0x80 else 10) + 16 + 4
        t = 0xF840
        for n, extra in ((6, 4), (3, 16 + 4), (3, 4), (3, 16 + 4), (2, 0)):
            for i in range(n):
                t += 0x30
                c += 12 + 8 + (10 if i < n - 1 else 14) + (8 + 18 if ram[t] & 0x80 else 10)
            c += extra
        return c + 16 + (c + 16) // 64

    def vblank_own(self, ram, regs):
        """the 68000's instruction times of VBlank's own code (vblank.c), the short path when
        v_frameReady is 0 at entry, else the full one, one bus spin a request, 56 a write to the
        Z80's RAM, as the oracle timed them (out/cycles/vbtime.py)"""
        c = 16 + 34 + 24 + 8 + 56 + 24 + 8 + 120 + 16 + 8 + 8 + 16 + 10 + 20 + 18 + 12
        count = ram[self.syms['v_soundCountdown']]
        c += 8 + 16 + (8 + 16 if count == 1 else 10) if count else 10
        c += 16 + (8 + 8 + 12 + 12 if w16(ram, self.syms['v_frameDivider']) == 0 else 10) + 12
        if not ram[v_frameReady]:
            c += 8 + 34 + 24 + 8 + 56 + 24 + 8 + 16 + 18 + 124 + 20
        else:
            c += 10 + 12 + 10 + 16 + 18 + 18 + 18 + 20 + 34 + 24 + 8 + 56 + 24 + 8 + 16 + 18 + 18 + 20 + 18 + 16 + 124 + 20
        return c + c // 64

    def offset_tiles(self, ram, regs):
        """the 68000's instruction times of OffsetTiles, one row of 16 words at a0 a call (its
        outer dbf branches back to the entry, so the records count each row as a call), the last
        (d7 0) with the rts"""
        at, n = regs[8] & 0xFFFF, regs[7] & 0xFFFF
        c = 4 + 4 + (10 if n else 14 + 16)
        for k in range(16):
            c += 74 if w16(ram, (at + 2 * k) & 0xFFFF) & 0x7FF else 64
        return c + c // 64

    def fade_out(self, ram, regs):
        """the 68000's instruction times of SoundFadeOut's own code (sound.c), no fade 42, the
        delay 76, a step over the tracks at $F870 (the stop's path taken as a step)"""
        if not ram[0xF804]:
            return 42
        if ram[0xF806]:
            return 76
        c = 102 + 4 + 16
        for k in range(6):
            t = 0xF870 + 0x30 * k
            c += 8 + 12 + (10 if k < 5 else 14) + (10 if not ram[t] & 0x80 else 8 + 16 + (8 + 16 + 10 if (ram[t + 9] + 1) & 0x80 else 10 + 18))
        for k in range(3):
            t = 0xF870 + 0x30 * (6 + k)
            c += 8 + 12 + (10 if k < 2 else 14) + (10 if not ram[t] & 0x80 else 8 + 16 + 16 + (8 + 16 + 10 if (ram[t + 9] + 1) & 0xFF >= 0x10 else 10 + 12 + 18))
        return c + c // 64

    def draw_flags(self, ram):
        """the flags (+2) of the objects in the draw list"""
        n = w16(ram, v_drawCount)
        return [ram[(w16(ram, v_drawList + 2 * i) + 2) & 0xFFFF] for i in range(min(n, 0x80))]

    def bus16(self, ram, a):
        a &= 0xFFFFFF
        return w16(ram, a & 0xFFFF) if a >= 0xFF0000 else w16(self.rom, a)

    def pieces(self, a4, step):
        a4 &= 0xFFFFFF
        rom, n = self.rom, 0
        while a4 + step <= len(rom) and n < 80:
            n += 1
            if rom[a4] & 0x80:
                break
            a4 += step
        return n

    def collide(self, ram, regs):
        """the 68000's instruction times of CollideLists (player_collide.c), the refresh added"""
        c = 5 * 8 + 4 + 6 * 12 + 8 + 4
        odd = ram[self.syms['v_gameFrames'] + 1] & 1
        for k, s in enumerate(range(OBJECTS, OBJECTS_END, 0x60)):
            n = 59 - k
            c += 8 + 8 + (10 if n else 14)
            if not ram[s] | ram[s + 1]:
                c += 10
                continue
            c += 12 + 12 + 12 + 12 + 4 + 8
            kind = ram[s + 0x21]
            if kind & 0x42:
                c += 8 + 16 + (10 + 10 + (10 if n & 1 else 8) if odd else 8 + 10 + (8 + 10 if n & 1 else 10))
                if odd != (n & 1):
                    c += 8 + 16 + 16 + 4 * 32 + (8 + 16 if ram[s + 0x23] & 0x20 else 10)
            else:
                c += 10
            c += 4 + 8
            if kind & 0x90:
                c += 8 + 8 + 16 + 10 + 4 * 32 + (8 + 8 + 16 if kind & 0x10 else 10)
            else:
                c += 10
            c += 10 + (8 + 20 + 20 + 12 + 12 + 8 + 16 if kind & 0x20 else 10)
            c += 10 + (8 + 8 + 16 if kind & 1 else 10)
        c += 16
        return c + c // 64

    def shots_targets(self, ram, regs):
        """the 68000's instruction times of ShotsHitTargets (player_collide.c), the refresh added,
        the frame's RAM stands in for the routine's (the hits' writes are not applied)"""
        syms = self.syms
        targets = w16(ram, syms['v_targetCount'])
        if targets >= 0x8000:
            return 36
        c = 12 + 10 + 4 + 4 + 4
        s = regs[13] & 0xFFFF
        for n in range(3, -1, -1):
            c += 8
            if not w16(ram, s) or not ram[(s + 0x21) & 0xFFFF] & 0x40:
                c += (10 if not w16(ram, s) else 12 + 16 + 10) + 8 + (10 if n else 14)
                s = (s + 0xC0) & 0xFFFF
                continue
            c += 12 + 12 + 4 + 4 + 4 + 12 + 4 + 4 + 4 + 8 + 12
            x0 = (w16(ram, (s + 0x10) & 0xFFFF) - 8) & 0xFFFF
            x1 = (x0 + 16) & 0xFFFF
            y0 = (w16(ram, (s + 0x14) & 0xFFFF) - 8) & 0xFFFF
            y1 = (y0 + 16) & 0xFFFF
            for k in range(targets, -1, -1):
                t = w16(ram, (syms['v_targetList'] + 2 * (targets - k)) & 0xFFFF)
                c += 8 + 12
                box = [(x1 - w16(ram, (t + 0x34) & 0xFFFF)) & 0xFFFF < 0x8000,
                       (x0 - w16(ram, (t + 0x36) & 0xFFFF)) & 0xFFFF >= 0x8000,
                       (y0 - w16(ram, (t + 0x32) & 0xFFFF)) & 0xFFFF >= 0x8000,
                       (y1 - w16(ram, (t + 0x30) & 0xFFFF)) & 0xFFFF < 0x8000]
                miss = False
                for ok in box:
                    if not ok:
                        c += 10
                        miss = True
                        break
                    c += 8 + 12
                if miss:
                    c += 10 if k else 14
                    continue
                f3s, f3t = ram[(s + 0x23) & 0xFFFF], ram[(t + 0x23) & 0xFFFF]
                flash = ram[syms['v_flashFlags']]
                if ram[(t + 0x21) & 0xFFFF] & 0x10:
                    c += 10 + 16
                    if not flash & 4:
                        c += 8 + 12
                        if not w16(ram, syms['v_bossHealth']):
                            c += 10 + (10 if k else 14)
                            continue
                        c += 8
                    else:
                        c += 10
                    c += 16
                    if f3s & 2:
                        c += 8 + 14
                        if t != w16(ram, syms['v_homingTarget']):
                            c += 10 + (10 if k else 14)
                            continue
                        c += 8
                    else:
                        c += 10
                    c += 16
                    if flash & 2:
                        c += 10
                        blocked = True
                    elif f3t & 0x10:
                        c += 12 + 16 + 10
                        blocked = True
                    else:
                        c += 12 + 16 + 12 + 12 + 12 + 8 + 4
                        blocked = bool(f3s & 0xF & f3t)
                        c += 10 if blocked else 12
                    if not blocked:
                        c += 16 + (8 + 8 + 20 + 20 if f3t & 0x80 else 10) + 20 + 20 + 20 + 16
                        c += 10 if f3s & 0x80 else 8 + 4 + 20
                        mult = w16(ram, (t + 0x24) & 0xFFFF)
                        c += 12 + 16 + 20 + 16 + 38 + 8 + 2 * bin(mult).count('1') + 16
                        power = w16(ram, (s + 0x26) & 0xFFFF)
                        down = (w16(ram, syms['v_bossHealth']) - (power * mult & 0xFFFF)) & 0xFFFF >= 0x8000
                        c += 12 + 16 * 6 + 18 + 10 if down else 10
                        break
                else:
                    c += 8 + 10 + 12
                    if w16(ram, (t + 0x24) & 0xFFFF) >= 0x8000:
                        c += 10 + (10 if k else 14)
                        continue
                    c += 12 + 16
                    if f3t & 0x10:
                        c += 10
                        blocked = True
                    else:
                        c += 8 + 12 + 12 + 8 + 4
                        blocked = bool(f3s & 0xF & f3t)
                        c += 10 if blocked else 8
                    if not blocked:
                        c += 20 + 20 + 8 + 20 + 12 + 16 + 16
                        left = (w16(ram, (t + 0x24) & 0xFFFF) - w16(ram, (s + 0x26) & 0xFFFF)) & 0xFFFF
                        if left < 0x8000:
                            c += 10 + 16 + (10 if f3s & 0x80 else 12 + 4 + 20 + 10)
                            break
                        c += 8 + 12 + 4 + 12 + 16
                        if f3t & 0x40:
                            c += 8 + 16 + (8 + 16 if w16(ram, syms['v_targets']) == 0 else 10)
                        else:
                            c += 10
                        c += 16 + (10 if f3t & 0x80 else 12 + 18 + 10)
                        break
                c += 20 + 16 + 20 + 20 + 10
                break
            c += 8 + (10 if n else 14)
            s = (s + 0xC0) & 0xFFFF
        c += 16
        return c + c // 64

    def player_hostiles(self, ram, regs):
        """the 68000's instruction times of PlayerHitHostiles (player_collide.c), the refresh added"""
        syms = self.syms
        if ram[syms['v_playerAction'] + 1] & 0x10:
            return 42
        c = 16 + 12 + 16 + (8 + 16 if (ram[syms['v_grabTimer']] - 1) & 0xFF >= 0x80 else 10) + 20 + 8 + 12
        p = 0xA400
        if not ram[p + 0x21]:
            return c + 10 + 16
        c += 12 + 4 * (12 + 4 + 12) + 8 + 12
        k = w16(ram, syms['v_hostileCount'])
        if k >= 0x8000:
            return c + 10 + 16
        c += 12

        def sx(a):
            v = ram[a]
            return v - 0x100 if v & 0x80 else v
        x0 = (sx(p + 0x2A) + w16(ram, p + 0x10)) & 0xFFFF
        x1 = (sx(p + 0x2B) + w16(ram, p + 0x10)) & 0xFFFF
        y0 = (sx(p + 0x28) + w16(ram, p + 0x14)) & 0xFFFF
        y1 = (sx(p + 0x29) + w16(ram, p + 0x14)) & 0xFFFF
        for i in range(k, -1, -1):
            h = w16(ram, (syms['v_hostileList'] + 2 * (k - i)) & 0xFFFF)
            c += 8 + 12
            box = [(x1 - w16(ram, (h + 0x3C) & 0xFFFF)) & 0xFFFF < 0x8000,
                   (x0 - w16(ram, (h + 0x3E) & 0xFFFF)) & 0xFFFF >= 0x8000,
                   (y0 - w16(ram, (h + 0x3A) & 0xFFFF)) & 0xFFFF >= 0x8000,
                   (y1 - w16(ram, (h + 0x38) & 0xFFFF)) & 0xFFFF < 0x8000]
            miss = False
            for ok in box:
                if not ok:
                    c += 10
                    miss = True
                    break
                c += 12 + 12
            c -= 0 if miss else 12 - 16
            if not miss:
                if ram[(h + 0x23) & 0xFFFF] & 0x20:
                    c += 8 + 20 + 10
                elif ram[p + 0x23] & 0x10:
                    c += 10 + 16 + 10
                else:
                    c += 10 + 16 + 8 + 20 + 12 + 6
                    kind = ram[(h + 0x21) & 0xFFFF]
                    if kind & 0x40:
                        c += 8 + 12 + 8 + 16 + 12 + 16
                        damage = w16(ram, (h + 0x26) & 0xFFFF)
                        health = w16(ram, syms['v_health'])
                        if health == 1:
                            c += 8 + 16 + 10
                        else:
                            c += 10 + 16 + (8 + 16 + 10 if (health - damage) & 0xFFFF >= 0x8000 else 10)
                        c += 8 + 8 + 16 + 4 + 18 + 18 + (8 + 16 if w16(ram, syms['v_damage']) == 0x9999 else 10) + 28 + 12 + 20 + 16 + 16
                        if kind & 2:
                            c += 10 + 16
                        else:
                            lo, hi = 0x10, 0x3C
                            c += 8 + 16 + 8 + 8 + 12
                            if not w16(ram, syms['v_difficulty']):
                                lo, hi = 0x20, 0x78
                                c += 8 + 8 + 8
                            else:
                                c += 10
                            c += 4
                            if (lo - damage) & 0xFFFF < 0x8000:
                                c += 8 + 12 + 16
                            else:
                                c += 10 + 4 + (8 + 12 + 16 if (hi - damage) & 0xFFFF >= 0x8000 else 10 + 12 + 16)
                        return c + c // 64
                    c += 10 + 6
                    if not kind & 2:
                        c += 10
                    elif ram[syms['v_grabTimer']] < 0x80:
                        c += 8 + 12 + 10
                    elif not ram[p + 0x21] & 1:
                        c += 8 + 12 + 8 + 16 + 8 + 10 + 10
                    else:
                        c += 8 + 12 + 8 + 16 + 10 + 20 + 20 + 20
            c += 10 if i else 14
        c += 16
        return c + c // 64

    def special_targets(self, ram, regs):
        """the 68000's instruction times of SpecialHitsTargets' loops (player_collide.c), the box
        tests over the hostiles and the targets, the hits' own work taken as a miss"""
        syms = self.syms
        a = 0xC5C0
        if not w16(ram, a):
            return 42
        if not ram[a + 0x21]:
            return 66
        x = w16(ram, a + 0x10); y = w16(ram, a + 0x14)
        x0, x1, y0, y1 = (x - 28) & 0xFFFF, (x + 28) & 0xFFFF, (y - 30) & 0xFFFF, (y + 30) & 0xFFFF
        def fail(t, o):
            r = lambda off: w16(ram, (t + off + o) & 0xFFFF)
            if (x1 - r(0x34)) & 0x8000: return 0
            if not (x0 - r(0x36)) & 0x8000: return 1
            if not (y0 - r(0x32)) & 0x8000: return 2
            if (y1 - r(0x30)) & 0x8000: return 3
            return 4
        box = lambda f: f * 20 + 22 if f < 4 else 80
        c = 16 + 24 + 12 + 64 + 8 + 12
        k = w16(ram, syms['v_hostileCount'])
        if k < 0x8000:
            c += 12
            for i in range(k + 1):
                f = fail(w16(ram, (syms['v_hostileList'] + 2 * i) & 0xFFFF), 8)
                c += 8 + box(f) + (10 if i < k else 14) + (20 if f == 4 else 0)
        else:
            c += 10
        c += 32
        k = w16(ram, syms['v_targetCount'])
        if k >= 0x8000:
            return c + 26
        c += 12
        flash = ram[syms['v_flashFlags']]
        for i in range(k + 1):
            t = w16(ram, (syms['v_targetList'] + 2 * i) & 0xFFFF)
            f = fail(t, 0)
            c += 8 + box(f) + (10 if i < k else 14)
            if f < 4:
                continue
            c += 12
            if ram[(t + 0x21) & 0xFFFF] & 0x10:                  # a boss part (as player_collide.c)
                c += 26
                if not flash & 4:
                    c += 20
                    if not w16(ram, syms['v_bossHealth']):
                        c += 10
                        continue
                    c += 8
                else:
                    c += 10
                c += 36
                if flash & 2:
                    c += 10
                    continue
                c += 24
                if ram[(t + 0x23) & 0xFFFF] & 0x10:
                    c += 10
                    continue
                c += 52 + 20 + 12 + 16 + 20 + 20 + 16 + 12 + 20 + 16 + 38 + 8 + 2 * bin(w16(ram, (t + 0x24) & 0xFFFF)).count('1') + 16 + 10
            else:
                c += 30
                if w16(ram, (t + 0x24) & 0xFFFF) & 0x8000:
                    c += 10
                    continue
                c += 68
                if ram[(t + 0x23) & 0xFFFF] & 0x10:
                    c += 10
                    continue
                c += 76 + 48
                left = (w16(ram, (t + 0x24) & 0xFFFF) - w16(ram, 0xC5E6)) & 0xFFFF
                c += 10 if left < 0x8000 else 28 + (24 + (24 if w16(ram, syms['v_targets']) == 0 else 10) if ram[(t + 0x23) & 0xFFFF] & 0x40 else 10) + 16 + (12 if ram[(t + 0x23) & 0xFFFF] & 0x80 else 40)
        c += 16
        return c + c // 64

    def bus8(self, ram, a):
        a &= 0xFFFFFF
        return ram[a & 0xFFFF] if a >= 0xFF0000 else self.rom[a]

    def rle_run(self, ram, s):
        """an RLE command at s, (the source bytes it takes, the cycles its loop charges, the bytes out)"""
        c = self.bus8(ram, s)
        n = (c & 0x1F) + 1
        if c & 0x80:
            n = ((c >> 2) & 0x1F) + 2
            return 2, 22 * n, n
        if (c & 0x60) == 0x20:
            return 2, 18 * (n + 1), n + 1
        if (c & 0x60) == 0x60:
            return 2 + n + 1, 30 * (n + 1), 2 * (n + 1)
        if c & 0x40:
            return 3, 26 * (n + 1), 2 * (n + 1)
        return 1 + n, 22 * n, n

    def rle_chunk(self, ram, regs):
        """51 a run, until the source (a1) reaches its end (a4) or $400 bytes are out"""
        s, end, out, runs = regs[9] & 0xFFFFFF, regs[12] & 0xFFFFFF, 0, 0
        while runs < 0x400 and (runs == 0 or (s < end and out < 0x400)):
            took, c, b = self.rle_run(ram, s)
            s += took
            out += b
            runs += 1
        return 51 * runs

    def clear_vram(self, ram, words):
        """13 cycles a word, and the VDP's slots while the display runs (register 1's shadow in
        v_vdpRegs, about 24 cycles a word over a whole frame, 4,132,366 master clocks on $6000)"""
        on = ram[self.syms['v_vdpRegs'] + 3] & 0x40
        return words * (13 + (24 if on else 0))

    def sprite_list(self, ram, regs):
        """the 68000's instruction times of DrawSpriteList (sprites.c), 148 a sprite of the list at
        a0 (in RAM or ROM), the count taken as under the limit"""
        count = ram[0xBE00]
        if not count:
            return 54
        a0 = regs[8] & 0xFFFFFF
        c = 4 + 12 + 12 + 12
        n = 0
        while n < 0x50 and self.bus16(ram, a0) != 0xFFFF:
            n += 1
            a0 += 8
        c += n * 148 - 2 + 12 + 12 + 4 + 16
        return c + c // 64

    def shadow(self, ram, regs):
        """130 when the shot $300 slots below ($360 on odd frames) is the shadow's"""
        obj = regs[13] & 0xFFFF
        src = (obj - (0x360 if ram[self.syms['v_gameFrames'] + 1] & 1 else 0x300)) & 0xFFFF
        return 130 if w16(ram, (obj + 0x48) & 0xFFFF) == w16(ram, src) else 0

    def sound_request(self, ram, regs):
        """the request SoundTakeRequests makes of the queue, 236 an effect's start and 697 a
        channel of it, 973 a voice's"""
        best, req = ram[self.syms['v_sndPriority']] & 0x7F, ram[self.syms['v_sndRequest']]
        for k in range(4 if req == 0xFF else 0):          # (the queue, when SoundTakeRequests' changes are not in the RAM yet)
            q = ram[self.syms['v_soundQueue'] + k]
            if q and self.rom[PRIORITIES + ((q - 1) & 0xFF)] & 0x7F >= best:
                best, req = self.rom[PRIORITIES + ((q - 1) & 0xFF)] & 0x7F, q
        if 0x40 <= req < 0x80 or 0xA0 <= req < 0xF9:
            ptr = int.from_bytes(self.rom[EFFECTS + 4 * (req + 0x1D if req < 0x80 else req - 0xA0):][:4], 'big')
            return 236 + 697 * self.rom[ptr + 3]
        return 973 if 0x10 <= req < 0x3F else 0

    def flash(self, ram, regs):
        """189 a colour of the list at a2, when a flash runs"""
        if not w16(ram, self.syms['v_flashTimer']) and not ram[self.syms['v_flashFlags']] & 1:
            return 0
        return 189 * (self.bus16(ram, regs[10]) + 1)


def records(path):
    """(pc, frame, flags, ram_in, time, calls) a record, parsing only what the model needs, a call
    is (pc, depth, seq, regs_in or None, time, diff)"""
    f = open(path, 'rb')
    if f.read(2) == b'\x1f\x8b':
        f.seek(0)
        f = gzip.GzipFile(fileobj=f)
    else:
        f.seek(0)
    while True:
        try:
            hdr = f.read(24)
            if len(hdr) < 24:
                return
            magic, total, pc, frame, flags, n_calls = struct.unpack('<6I', hdr)
            blob = f.read(total - 24)
        except EOFError:
            return                                        # (a capture cut short)
        if len(blob) < total - 24:
            return
        o = NREGS * 8
        ram_in = blob[o:o + 0x10000]
        o += 0x20000
        if not flags & 32:
            continue
        time = struct.unpack_from('<4I', blob, o); o += 16
        calls = []
        for _ in range(n_calls):
            cpc, depth, seq = struct.unpack_from('<3I', blob, o); o += 12
            regs = struct.unpack_from('<%dI' % NREGS, blob, o) if (cpc & IO_FLAGS or (cpc & 0xFFFFFF) in NEED_REGS) else None
            o += NREGS * 8 + 16
            nd, = struct.unpack_from('<I', blob, o); o += 4
            diff = blob[o:o + 4 * nd]; o += 4 * nd       # (u16 offset, old, new) a byte the call changed
            calls.append((cpc, depth & 0x7FFFFFFF, seq, regs, struct.unpack_from('<4I', blob, o), diff))
            o += 16
        calls.sort(key=lambda c: c[2])
        yield pc, frame, flags, ram_in, time, calls


NEED_REGS = set()


def span(t):
    return (t[1] - t[0]) + (t[3] - t[2]) * FRAME


class Vdp:
    """The DMAs charged as native/hal_native.c charges them, from the control-port writes"""

    def __init__(self):
        self.regs = {1: 0x74, 23: 0}
        self.first = 0

    BLANK = 38 * 3420                                     # the vertical blank, 38 lines from the interrupt

    def command(self, cmd, at=0):
        """the 68k cycles a DMA command holds the 68k for, started at master clock `at` of the
        frame, line by line at each line's rate, as hal_native.c dma_command"""
        if not cmd & 0x80 or not self.regs[1] & 0x10 or self.regs[23] & 0x80:
            return 0
        words = (self.regs.get(19, 0) | self.regs.get(20, 0) << 8) or 0x10000
        cd = (cmd >> 30 & 3) | (cmd >> 2 & 0x3C)
        h40, on, vram = self.regs.get(12, 0x81) & 1, self.regs[1] & 0x40, (cd & 7) == 1
        vint = 788 if h40 else 770
        t = t0 = at % 896040
        while words:
            line = (t + vint) // 3420
            start = line * 3420 - vint
            blank = not on or line % 262 < 37
            rate = (102 if h40 else 83) if blank and vram else (198 if h40 else 161) if blank else (9 if h40 else 8) if vram else (18 if h40 else 16)
            can = (start + 3420 - t) * rate // 3420
            if can >= words:
                t += words * 3420 // rate
                words = 0
            else:
                words -= can
                t = start + 3420
        return (t - t0) // 7

    def setreg(self, v):
        if v >> 14 == 2:
            self.regs[v >> 8 & 0x1F] = v & 0xFF

    def write(self, value, width, at=0):
        if width == 4:
            self.first = 0
            self.setreg(value >> 16)
            self.setreg(value & 0xFFFF)
            return self.command(value, at) if value >> 30 != 2 else 0
        value &= 0xFFFF
        self.setreg(value)
        if self.first:
            cmd = self.first << 16 | value
            self.first = 0
            return self.command(cmd, at)
        if value >> 14 != 2:
            self.first = value
        return 0


def frame_cost(rec, costs, model, detail=None):
    """(actual, predicted) master clocks of the record's frame, the nested vertical blank left out,
    detail, a dict, collects per routine the own and modelled master clocks. The RAM a routine
    sees is the frame's at its start with the changes of the calls finished before it (their
    diffs), so a count follows the frame's own objects and lists."""
    pc, frame, flags, ram_in, time, calls = rec
    actual = span(time)
    ram = bytearray(ram_in)
    predicted = (model.terms[pc](ram, None) if pc in model.terms else costs.get(pc, 0)) * 7
    vdp = Vdp()
    irq_depth = None
    kids = {}
    top_irq = 0                                           # a vertical blank interrupting the routine itself
    stack = []                                            # the open calls, (index, depth, diff)
    for i, (cpc, depth, seq, regs, t, diff) in enumerate(calls):
        if irq_depth is not None:
            if depth > irq_depth:
                continue
            irq_depth = None
        if cpc & IRQ_FLAG:
            irq_depth = depth
            actual -= span(t)
            if cpc & 0xFFFFFF == HINT_CODE:               # an H-interrupt's exception, its handler's span aside (hal_native.c cpu_charge_hint)
                predicted += HINT_EXCEPTION
            if detail is not None:
                while stack and not stack[-1][1] < depth:
                    j, _, d = stack.pop()
                    for k in range(0, len(d), 4):         # (the finished calls' changes, as below)
                        ram[d[k] | d[k + 1] << 8] = d[k + 3]
                took = span(t) + (HINT_EXCEPTION if cpc & 0xFFFFFF == HINT_CODE else 0)
                if stack:
                    kids[stack[-1][0]] = kids.get(stack[-1][0], 0) + took   # (not the interrupted routine's own)
                else:
                    top_irq += took
            continue
        if cpc & IO_FLAGS:
            if cpc & 0x40000000 and (cpc & 0xFFFFFE) == 0xC00004:
                c = vdp.write(regs[0], regs[1], predicted) * 7
                predicted += c
                if detail is not None:
                    d = detail.setdefault('dma', [0, 0, 0]); d[1] += c; d[2] += 1
            continue
        while stack and not stack[-1][1] < depth:
            j, _, d = stack.pop()
            for k in range(0, len(d), 4):
                ram[d[k] | d[k + 1] << 8] = d[k + 3]
        c = costs.get(cpc, 0) * 7
        term = model.terms.get(cpc)
        if term:
            model.diff, model.parent = diff, (calls[stack[-1][0]][0] & 0xFFFFFF if stack else None)
            c += term(ram, regs) * 7
        predicted += c
        if detail is not None:
            if stack:
                kids[stack[-1][0]] = kids.get(stack[-1][0], 0) + span(t)
            kids.setdefault(i, 0)
            d = detail.setdefault(cpc, [0, 0, 0]); d[1] += c; d[2] += 1
            detail.setdefault('_own', []).append((i, cpc, t, c))
        stack.append((i, depth, diff))
    if detail is not None:
        top = top_irq
        for i, cpc, t, c in detail.pop('_own'):
            detail[cpc][0] += span(t) - kids[i]
            if '_percall' in detail:
                detail['_percall'].append((cpc, span(t) - kids[i], c))
            if calls[i][1] == 1:
                top += span(t)
        d = detail.setdefault(pc, [0, 0, 0]); d[0] += span(time) - top; d[1] += costs.get(pc, 0) * 7; d[2] += 1
        for cpc, depth, seq, regs, t, diff in calls:
            if not cpc & (IO_FLAGS | IRQ_FLAG) and cpc not in costs and cpc in model.ported:
                detail.setdefault('uncosted', {}).setdefault(cpc, [0, 0])
                detail['uncosted'][cpc][0] += span(t); detail['uncosted'][cpc][1] += 1
    return actual, predicted


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('files', nargs='+')
    ap.add_argument('--rom', default=os.path.join(ROOT, 'Alien Soldier (J) [!].bin'))
    ap.add_argument('--costs', default=os.path.join(ROOT, 'tools', 'hybrid', 'costs.txt'), help='the cost table to check')
    ap.add_argument('--residuals', type=int, default=0)
    ap.add_argument('--frames', default='', help='LO-HI: the frames to take')
    ap.add_argument('--missed', action='store_true')
    ap.add_argument('--frame', type=int, default=-1, help='print this frame\'s routines, own time against the model')
    ap.add_argument('--near', type=int, default=100000, help='a heavy frame: within this many master clocks of the frame (--residuals)')
    ap.add_argument('--term', default='', help='a routine: its own time against its model, call by call')
    a = ap.parse_args()
    syms = load_symbols()
    names = {v: k for k, v in syms.items()}
    ported = protos.load(*sorted(glob.glob(os.path.join(ROOT, 'src', '*.h'))))
    costs = load_costs(ported, a.costs)
    model = Model(open(a.rom, 'rb').read(), syms, ported)
    model.costs = costs
    NEED_REGS.update(pc for pc, t in model.terms.items())
    lo, hi = (int(x) for x in a.frames.split('-')) if a.frames else (0, 1 << 30)
    errs, missed, false, hit, heavy, lag_actual, nrec, uncosted = [], [], [], 0, {}, 0, 0, {}
    term_pc, percall = (syms[a.term] if a.term else None), []
    for path in a.files:
        rows = []                                         # (record, actual, predicted, v_frameReady at entry)
        for rec in records(path):
            pc, frame, flags, ram, time, calls = rec
            if pc != VBLANK or not lo <= frame < hi:
                continue
            ready = ram[v_frameReady] | ram[v_frameReady + 1]
            if not ready:                                 # the short path, the last frame's logic still runs (its record spans the frame)
                if rows and rows[-1][1] <= FRAME and rows[-1][0][1] >= frame - 1:   # (not in a sampled capture, --stride)
                    rows[-1] = rows[-1][:1] + (FRAME + 1,) + rows[-1][2:]
                continue
            if term_pc is not None:
                d = {'_percall': []}
                act, pred = frame_cost(rec, costs, model, d)
                percall += [(frame, own, mod) for cpc, own, mod in d['_percall'] if cpc == term_pc]
            else:
                act, pred = frame_cost(rec, costs, model)
            rows.append((rec, act, pred, ready))
            if frame == a.frame:
                d = {}
                frame_cost(rec, costs, model, d)
                print('%s frame %d: actual %d predicted %d' % (os.path.basename(path), frame, act, pred))
                d.pop('uncosted', None)
                for k, (own, mod, n) in sorted(d.items(), key=lambda kv: -abs(kv[1][0] - kv[1][1]))[:25]:
                    print('  %-8s %-24s own %8d model %8d  %5d calls' % (k if k == 'dma' else '%06X' % k, 'DMA' if k == 'dma' else names.get(k, ''), own, mod, n))
        for i, (rec, pa, pp, ready) in enumerate(rows):
            lag, plag = pa > FRAME, pp > FRAME
            lag_actual += lag
            nrec += 1
            errs.append(abs(pa - pp))
            if lag and plag:
                hit += 1
            elif lag:
                missed.append((path, rec[1], pa, pp))
            elif plag:
                false.append((path, rec[1], pa, pp))
            if a.residuals and (lag or plag or abs(pa - FRAME) < a.near):
                d = {}
                frame_cost(rec, costs, model, d)
                for cpc, (t, n) in d.pop('uncosted', {}).items():
                    u = uncosted.setdefault(cpc, [0, 0]); u[0] += t; u[1] += n
                for k, (own, mod, n) in d.items():
                    h = heavy.setdefault(k, [0, 0, 0, 0])
                    h[0] += abs(own - mod); h[1] += own; h[2] += mod; h[3] += n
    errs.sort()
    print('%d frames: median |error| %d master clocks (90%% %d); lag frames %d: predicted %d, missed %d, false %d'
          % (nrec, errs[len(errs) // 2] if errs else 0, errs[len(errs) * 9 // 10] if errs else 0, lag_actual, hit, len(missed), len(false)))
    if a.missed:
        for path, frame, pa, pp in missed:
            print('  missed %s frame %d: actual %d predicted %d' % (os.path.basename(path), frame, pa, pp))
        for path, frame, pa, pp in false:
            print('  false  %s frame %d: actual %d predicted %d' % (os.path.basename(path), frame, pa, pp))
    if term_pc is not None and percall:
        diffs = sorted(own - mod for _, own, mod in percall)
        n = len(diffs)
        print('%s: %d calls, own - model master clocks: median %d, mean %d, 10%% %d, 90%% %d (cycles: median %.1f)'
              % (a.term, n, diffs[n // 2], sum(diffs) // n, diffs[n // 10], diffs[n * 9 // 10], diffs[n // 2] / 7))
        for frame, own, mod in sorted(percall, key=lambda r: -abs(r[1] - r[2]))[:8]:
            print('  frame %d: own %d model %d (%+d)' % (frame, own, mod, own - mod))
    if a.residuals:
        rows = sorted(heavy.items(), key=lambda kv: -kv[1][0])[:a.residuals]
        print('%-8s %-24s %10s %10s %10s %6s   (over the lag and near-lag frames)' % ('addr', 'routine', 'sum|own-mod|', 'own', 'model', 'calls'))
        for k, (res, own, mod, n) in rows:
            name = 'DMA' if k == 'dma' else names.get(k, '')
            print('%-8s %-24s %10d %10d %10d %6d' % (k if k == 'dma' else '%06X' % k, name, res, own, mod, n))
        if uncosted:
            print('ported routines that ran with no cost (their time, with their callees\'):')
            for cpc, (t, n) in sorted(uncosted.items(), key=lambda kv: -kv[1][0])[:a.residuals]:
                print('%06X   %-24s %10d %6d' % (cpc, names.get(cpc, ''), t, n))


if __name__ == '__main__':
    main()
