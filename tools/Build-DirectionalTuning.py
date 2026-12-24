"""Generate a PTF-only patch from the installed original type25 dodge data.
No original asset archives or unaffected database rows are packaged.
"""
from __future__ import annotations
import argparse
import copy
import pathlib
import statistics
import xml.etree.ElementTree as ET
import zipfile

ALIGN = ("init_align0", "init_align1", "init_sec_align0", "init_sec_align1")
FIELDS = ("actor_class_hash", "guard_stance_id", "guard_zone_id", "r_weapon_class_id", "l_weapon_class_id", "r_weapon_group_id", "l_weapon_group_id", "opp_actor_classes", "opp_r_weapon_class_id", "opp_l_weapon_class_id", "opp_r_weapon_group_id", "opp_l_weapon_group_id")

def pair_key(row: ET.Element) -> tuple[str, ...]:
    # Direction and end-guard tags differ by animation; the initial guard and
    # equipment/opponent selection must be identical. Unarmed-vs-unarmed is a
    # distinct native variant, identified by its explicit opponent tag.
    return tuple(row.get(k, "") for k in FIELDS)+(str("or_noweapon" in row.get("blk_mn_tags", "").split("+")),)

def generate(game: pathlib.Path, output: pathlib.Path) -> None:
    with zipfile.ZipFile(game / "Data" / "Tables.pak") as stock:
        entry=next(i for i in stock.infolist() if i.filename.endswith("/combat_action_perfect_block.xml"))
        entry.orig_filename=entry.filename.replace("/", "\\")
        root=ET.fromstring(stock.read(entry))
    table=root.find("table")
    assert table is not None and table.get("version")=="28"
    stock_rows=table.find("rows")
    assert stock_rows is not None
    dodge=[r for r in stock_rows if r.get("action_type_id")=="25"]
    index={}
    for r in dodge:
        k=(pair_key(r), r.get("input_class_id")); index.setdefault(k,[]).append(r)
    patch=ET.Element("database",root.attrib)
    target=ET.SubElement(patch,"table",table.attrib);target.append(copy.deepcopy(table.find("header")))
    rows=ET.SubElement(target,"rows")
    distance_changes=0
    sync_changes=0
    for back in dodge:
        if back.get("input_class_id")!="5":continue
        lateral=[]
        for direction in ("3","4"):
            matches=index.get((pair_key(back),direction),[])
            if len(matches)!=1:raise ValueError(f"Ambiguous directional match: {back.attrib} ({direction}: {len(matches)})")
            lateral.extend(matches)
        changed=copy.deepcopy(back)
        sync=float(back.get("sync_point")); desired=statistics.mean(float(r.get("sync_point")) for r in lateral)
        # Do not let timing data move too far away from its original authored
        # synchronization event. Keep the actual clip duration unchanged.
        new_sync=max(sync*0.90,min(sync*1.10,desired))
        assert float(back.get("block_time_to_start")) < new_sync < float(back.get("block_time_to_end"))
        if abs(new_sync-sync)>1e-6:
            changed.set("sync_point",f"{new_sync:.6f}");changed.set("block_time_to_hit",f"{new_sync:.6f}");sync_changes+=1
        if back.get("r_weapon_class_id") in {"4","7"}:
            for k in ALIGN:
                current=back.get(k).split(";")
                original=float(current[1]); reference=statistics.mean(float(r.get(k).split(";")[1]) for r in lateral)
                assert 2.45<original<2.55 and 1.7<reference<2.0
                current[1]=f"{reference:.6f}";changed.set(k,";".join(current))
            distance_changes+=1
        assert set(k for k in changed.attrib if changed.get(k)!=back.get(k)) <= set(ALIGN)|{"sync_point","block_time_to_hit"}
        rows.append(changed)
    assert len(rows)==42 and distance_changes==16 and sync_changes>30
    ET.indent(patch,space="  ")
    xml=ET.tostring(patch,encoding="utf-8",xml_declaration=True)
    with zipfile.ZipFile(output,"w",compression=zipfile.ZIP_DEFLATED) as pak:
        pak.writestr("Libs/Tables/combat/combat_action_perfect_block__manualdodging.xml",xml)
    with zipfile.ZipFile(output) as pak:assert pak.testzip() is None
    print(f"Directional dodge PTF: {len(rows)} back rows, {distance_changes} alignment adjustments, {sync_changes} synchronization adjustments")

if __name__=="__main__":
    parser=argparse.ArgumentParser();parser.add_argument("game",type=pathlib.Path);parser.add_argument("output",type=pathlib.Path);args=parser.parse_args();generate(args.game,args.output)
