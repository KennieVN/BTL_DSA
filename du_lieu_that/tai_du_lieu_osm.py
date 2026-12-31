#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Tải và chuẩn hóa dữ liệu xe buýt Hà Nội THẬT từ OpenStreetMap (Overpass API)
thành 3 tệp CSV đúng định dạng của BTL_web/BTL/common.cpp (docDoThi).
Không sửa đổi bất kỳ tệp nào trong BTL_web/.
"""

import json
import math
import os
import re
import sys
import unicodedata
from collections import defaultdict, deque

import requests

OUT_DIR = r"D:\BTL DSA\du_lieu_that"
RAW_CACHE = os.path.join(OUT_DIR, "osm_raw.json")
GEOM_OUT = os.path.join(OUT_DIR, "osm_route_geometries.json")

OVERPASS_URLS = [
    "https://overpass-api.de/api/interpreter",
    "https://overpass.kumi.systems/api/interpreter",
]

HEADERS = {
    "User-Agent": "BTL-DSA-HanoiBus/1.0",
    "Accept": "application/json",
}

REL_IDS = [
    12846900,  # 01: Bến xe Gia Lâm - Bến xe Yên Nghĩa
    12851968,  # 02: Bác Cổ - Bến xe Yên Nghĩa
    12744117,  # 05: Bến xe Yên Sở - ĐH Tài nguyên và Môi trường
    12822101,  # 16: Bến xe Mỹ Đình - Bến xe Yên Sở
    13009894,  # 22B: Bến xe Giáp Bát - Đô Nghĩa
    12849886,  # 24: Long Biên - Ngã Tư Sở - Cầu Giấy
    12928807,  # 29: Bến xe Giáp Bát - Tân Lập
    12864936,  # 60A: KĐT Pháp Vân, Tứ Hiệp - Công Viên Nước Hồ Tây
    12834879,  # 60B: Bến xe Nước Ngầm - ĐH Tài chính - Ngân hàng
    12853752,  # 104: Hoàng Liệt - Mỹ Đình
    12031903,  # BRT01: Bến xe Yên Nghĩa - Kim Mã
]

# Vùng nội đô Hà Nội
LAT_MIN, LAT_MAX = 20.945, 21.060
LON_MIN, LON_MAX = 105.735, 105.890

# Tọa độ cổng ĐH Thăng Long trên đường Nghiêm Xuân Yêm
TLU_LAT, TLU_LON = 20.97623, 105.81579

# Bán kính gom cụm complete-linkage (thử lần lượt từ nhỏ đến lớn)
CLUSTER_RADII_M = [125.0, 135.0, 145.0, 150.0]

# Vận tốc thực tế Hà Nội (km/h)
REGULAR_SPEED_KMH = 18.0
BRT_SPEED_KMH = 20.0


def haversine_km(lat1, lon1, lat2, lon2):
    R = 6371.0
    dp = math.radians(lat2 - lat1)
    dl = math.radians(lon2 - lon1)
    a = (
        math.sin(dp / 2) ** 2
        + math.cos(math.radians(lat1))
        * math.cos(math.radians(lat2))
        * math.sin(dl / 2) ** 2
    )
    return 2.0 * R * math.asin(math.sqrt(min(1.0, a)))


def chuan_hoa_ten(s):
    """Tương đương logic chuanHoaTen() trong BTL_web/BTL/hash.cpp."""
    s = s.replace("Đ", "D").replace("đ", "d").replace("Ð", "d").replace("ð", "d")
    s = unicodedata.normalize("NFD", s)
    s = "".join(ch for ch in s if unicodedata.category(ch) != "Mn")
    s = s.lower()
    s = re.sub(r"\s+", " ", s).strip()
    return s


def lam_sach_ten(s):
    s = s.replace(",", " - ")
    s = s.replace("\r", " ").replace("\n", " ").replace("\t", " ")
    s = re.sub(r"\s+", " ", s).strip()
    return s


def fetch_batch(ids):
    q = (
        "[out:json][timeout:60];("
        + "".join(f"relation({rid});" for rid in ids)
        + ");out body;>;out body qt;"
    )
    last_err = None
    for url in OVERPASS_URLS:
        try:
            print(f"Fetching batch {ids} from {url} ...")
            r = requests.post(url, data={"data": q}, headers=HEADERS, timeout=75)
            if r.status_code == 200:
                return r.json().get("elements", [])
            last_err = f"HTTP {r.status_code}: {r.text[:200]}"
            print("  Warning:", last_err)
        except Exception as e:
            last_err = str(e)
            print("  Error:", last_err)
    raise RuntimeError(f"Overpass failed for {ids}: {last_err}")


def load_or_fetch_osm():
    os.makedirs(OUT_DIR, exist_ok=True)
    if os.path.exists(RAW_CACHE) and os.path.getsize(RAW_CACHE) > 10000:
        print(f"Using cached OSM data: {RAW_CACHE}")
        with open(RAW_CACHE, "r", encoding="utf-8") as f:
            return json.load(f)

    # Thử tải 1 lần; nếu lỗi thì chia 2 đợt
    try:
        elements = fetch_batch(REL_IDS)
    except Exception as e:
        print("Single fetch failed, splitting into 2 batches:", e)
        mid = len(REL_IDS) // 2
        e1 = fetch_batch(REL_IDS[:mid])
        e2 = fetch_batch(REL_IDS[mid:])
        merged = {}
        for el in e1 + e2:
            merged[(el["type"], el["id"])] = el
        elements = list(merged.values())

    with open(RAW_CACHE, "w", encoding="utf-8") as f:
        json.dump(elements, f, ensure_ascii=False)
    print(f"Saved {len(elements)} OSM elements to {RAW_CACHE}")
    return elements


def chain_ways(way_ids, ways_map, nodes_map):
    """
    Nối các way của relation thành một danh sách các chuỗi tọa độ (polyline)
    theo đúng thứ tự thành viên trong relation.
    """
    polylines = []
    current = []
    current_node_ids = []

    for wid in way_ids:
        w = ways_map.get(wid)
        if not w or not w.get("nodes"):
            continue
        wn = [nid for nid in w["nodes"] if nid in nodes_map]
        if len(wn) < 2:
            continue
        coords = [(nodes_map[nid]["lat"], nodes_map[nid]["lon"]) for nid in wn]

        if not current:
            current = list(coords)
            current_node_ids = list(wn)
            continue

        # Nối nếu đầu/cuối trùng node id
        if current_node_ids[-1] == wn[0]:
            current.extend(coords[1:])
            current_node_ids.extend(wn[1:])
        elif current_node_ids[-1] == wn[-1]:
            current.extend(list(reversed(coords))[1:])
            current_node_ids.extend(list(reversed(wn))[1:])
        elif current_node_ids[0] == wn[-1]:
            # way đầu tiên bị đảo chiều
            current = list(reversed(current))
            current_node_ids = list(reversed(current_node_ids))
            current.extend(coords[1:])
            current_node_ids.extend(wn[1:])
        elif current_node_ids[0] == wn[0]:
            current = list(reversed(current))
            current_node_ids = list(reversed(current_node_ids))
            current.extend(coords[1:])
            current_node_ids.extend(wn[1:])
        else:
            # Nếu gần nhau (< 60 m) vẫn nối tiếp để không bị đứt vụn
            d_tail_head = haversine_km(current[-1][0], current[-1][1], coords[0][0], coords[0][1]) * 1000.0
            d_tail_tail = haversine_km(current[-1][0], current[-1][1], coords[-1][0], coords[-1][1]) * 1000.0
            if min(d_tail_head, d_tail_tail) < 60.0:
                if d_tail_tail < d_tail_head:
                    coords = list(reversed(coords))
                    wn = list(reversed(wn))
                current.extend(coords)
                current_node_ids.extend(wn)
            else:
                polylines.append(current)
                current = list(coords)
                current_node_ids = list(wn)

    if current:
        polylines.append(current)

    return polylines


def merge_main_polyline(polylines):
    """Ghép các đoạn polyline theo thứ tự để tạo 1 đường cung dài tính khoảng cách."""
    merged = []
    for pl in polylines:
        if not pl:
            continue
        if not merged:
            merged.extend(pl)
        else:
            # Chỉ thêm nếu tiếp nối cùng hướng hợp lý
            merged.extend(pl)
    return merged


def cumulative_lengths_km(poly):
    cum = [0.0]
    for i in range(1, len(poly)):
        cum.append(cum[-1] + haversine_km(poly[i - 1][0], poly[i - 1][1], poly[i][0], poly[i][1]))
    return cum


def project_point_onto_polyline(lat, lon, poly, cum, start_idx=0):
    """
    Chiếu điểm (lat, lon) lên polyline trong cửa sổ tiến dần từ start_idx,
    trả về (best_arc_km, best_dist_m, best_seg_idx).
    """
    best_dist = 1e18
    best_arc = 0.0
    best_seg = start_idx

    # Chuyển đổi phẳng cục bộ gần Hà Nội
    cos_lat = math.cos(math.radians(21.0))
    lat_to_m = 111320.0
    lon_to_m = 111320.0 * cos_lat

    n = len(poly)
    if n < 2:
        return 0.0, 1e18, 0

    for i in range(start_idx, n - 1):
        lat1, lon1 = poly[i]
        lat2, lon2 = poly[i + 1]
        dx = (lon2 - lon1) * lon_to_m
        dy = (lat2 - lat1) * lat_to_m
        px = (lon - lon1) * lon_to_m
        py = (lat - lat1) * lat_to_m
        seg_len2 = dx * dx + dy * dy
        if seg_len2 < 1e-6:
            t = 0.0
        else:
            t = (px * dx + py * dy) / seg_len2
            t = max(0.0, min(1.0, t))
        cx = t * dx
        cy = t * dy
        dist_m = math.hypot(px - cx, py - cy)
        if dist_m < best_dist:
            best_dist = dist_m
            seg_km = cum[i + 1] - cum[i]
            best_arc = cum[i] + t * seg_km
            best_seg = i

    return best_arc, best_dist, best_seg


def pick_representative_name(member_stops):
    """Chọn tên ngắn gọn, rõ địa danh nhất trong cụm điểm dừng."""
    def score(item):
        name = item["name"]
        # Ưu tiên tên có từ khóa địa danh nổi tiếng / bến xe / trường ĐH / công viên
        bonus = 0
        nl = name.lower()
        for kw in ["bến xe", "ngã tư", "đại học", "đh ", "công viên", "hồ ", "bệnh viện", "cầu ", "aeon", "times city", "royal city"]:
            if kw in nl:
                bonus -= 20
        # Tránh các tên chỉ có "Đối diện ..." hoặc số nhà dài dòng
        if nl.startswith("đối diện"):
            bonus += 15
        if re.match(r"^(số|no\.?|đối diện số)\s*\d+", nl):
            bonus += 10
        if "điểm đỗ" in nl or "lối ra" in nl:
            bonus += 5
        # Ưu tiên có nhiều tuyến đi qua hơn không? Đánh theo độ dài vừa phải
        return (bonus, len(name), name)

    best = min(member_stops, key=score)
    return best["name"]


def in_bbox(lat, lon):
    return (LAT_MIN <= lat <= LAT_MAX) and (LON_MIN <= lon <= LON_MAX)


def sort_route_key(ref):
    # Sắp xếp BRT01, 01, 02, 05, 16, 22B, 24, 29, 60A, 60B, 104
    m = re.match(r"^(\d+)(.*)$", ref)
    if m:
        return (0, int(m.group(1)), m.group(2))
    return (1, 0, ref)


def looks_like_excel_date(s):
    months = ["jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"]
    sl = s.lower()
    return any(m in sl for m in months) and bool(re.search(r"\d", sl))


def main():
    elements = load_or_fetch_osm()
    nodes = {}
    ways = {}
    rels = {}
    for el in elements:
        t = el["type"]
        if t == "node":
            nodes[el["id"]] = el
        elif t == "way":
            ways[el["id"]] = el
        elif t == "relation":
            rels[el["id"]] = el

    print(f"Loaded: {len(rels)} relations, {len(ways)} ways, {len(nodes)} nodes")

    # Thu thập trạm và hình học polyline cho từng tuyến theo đúng thứ tự REL_IDS
    route_records = []
    all_raw_stops = []

    for rid in REL_IDS:
        rel = rels.get(rid)
        if not rel:
            print(f"WARNING: relation {rid} missing!")
            continue
        tags = rel.get("tags", {})
        ref = str(tags.get("ref", rid)).strip()
        rname = tags.get("name", ref)

        way_ids = [m["ref"] for m in rel.get("members", []) if m["type"] == "way"]
        polylines = chain_ways(way_ids, ways, nodes)
        main_poly = merge_main_polyline(polylines)
        cum = cumulative_lengths_km(main_poly)

        # Chiếu từng node trạm lên toàn bộ polyline đường thật, rồi SẮP XẾP theo arc_km
        # (một số relation OSM ghi danh sách trạm không đúng thứ tự hành trình)
        stops = []
        for m in rel.get("members", []):
            if m["type"] != "node":
                continue
            nd = nodes.get(m["ref"])
            if not nd:
                continue
            name = lam_sach_ten(nd.get("tags", {}).get("name", ""))
            if not name:
                continue
            lat, lon = nd["lat"], nd["lon"]
            arc_km, dist_m, _ = project_point_onto_polyline(lat, lon, main_poly, cum, start_idx=0)
            stops.append({
                "osm_id": m["ref"],
                "name": name,
                "lat": lat,
                "lon": lon,
                "ref": ref,
                "arc_km": arc_km,
                "proj_dist_m": dist_m,
            })

        # Sắp xếp đúng thứ tự dọc theo đường phố thật, sau đó lọc vùng nội đô
        stops.sort(key=lambda s: s["arc_km"])
        stops = [s for s in stops if in_bbox(s["lat"], s["lon"])]

        # Tự động phát hiện và xoay vòng nếu điểm đầu way OSM lệch bến đầu (như tuyến 29: Nhổn -> BX Giáp Bát)
        big_jumps = [
            i for i in range(len(stops) - 1)
            if haversine_km(stops[i]["lat"], stops[i]["lon"], stops[i + 1]["lat"], stops[i + 1]["lon"]) > 3.0
        ]
        if len(big_jumps) == 1:
            cut = big_jumps[0]
            rotated = stops[cut + 1:] + stops[:cut + 1]
            rot_jumps = [
                i for i in range(len(rotated) - 1)
                if haversine_km(rotated[i]["lat"], rotated[i]["lon"], rotated[i + 1]["lat"], rotated[i + 1]["lon"]) > 3.0
            ]
            if not rot_jumps:
                jump_km = haversine_km(stops[cut]["lat"], stops[cut]["lon"], stops[cut + 1]["lat"], stops[cut + 1]["lon"])
                print(f"    -> Rotated route {ref} at idx {cut} (eliminated {jump_km:.2f} km wraparound jump: "
                      f"'{stops[cut]['name']}' -> '{stops[cut + 1]['name']}')")
                stops = rotated

        all_raw_stops.extend(stops)

        # Lưu polyline cắt gọn trong vùng nội đô để vẽ bản đồ nhẹ và chính xác
        clipped_polys = []
        for pl in polylines:
            seg = []
            for lat, lon in pl:
                if (LAT_MIN - 0.01 <= lat <= LAT_MAX + 0.01) and (LON_MIN - 0.01 <= lon <= LON_MAX + 0.01):
                    seg.append([round(lat, 6), round(lon, 6)])
                else:
                    if len(seg) >= 2:
                        clipped_polys.append(seg)
                    seg = []
            if len(seg) >= 2:
                clipped_polys.append(seg)

        route_records.append({
            "rel_id": rid,
            "ref": ref,
            "name": rname,
            "stops": stops,
            "polylines": clipped_polys,
        })
        print(f"  Route {ref:5s} (rel {rid}): {len(stops):2d} in-bbox stops | {len(polylines)} poly chunks | {rname}")

    # Gom trước các lần xuất hiện có cùng osm_id thành đơn vị cột dừng vật lý bất khả phân
    # (tránh việc cùng 1 node OSM bị tách vào 2 cụm khác nhau như tại BX Giáp Bát)
    atomic_map = {}
    atomic_units = []
    for s in all_raw_stops:
        oid = s["osm_id"]
        if oid not in atomic_map:
            unit = {
                "osm_id": oid,
                "lat": s["lat"],
                "lon": s["lon"],
                "members": [s],
                "refs": {s["ref"]},
            }
            atomic_map[oid] = unit
            atomic_units.append(unit)
        else:
            atomic_map[oid]["members"].append(s)
            atomic_map[oid]["refs"].add(s["ref"])

    def run_clustering_and_graph(radius_m):
        # Complete-linkage trên đơn vị osm_id + cấm gộp 2 node dừng thuộc cùng 1 tuyến (ref)
        clusters = []
        for u in atomic_units:
            best_c = None
            best_max_d = radius_m + 1e-9
            for c in clusters:
                if u["refs"] & c["refs"]:
                    continue
                ok = True
                cur_max_d = 0.0
                for x in c["members"]:
                    d = haversine_km(u["lat"], u["lon"], x["lat"], x["lon"]) * 1000.0
                    if d > radius_m:
                        ok = False
                        break
                    if d > cur_max_d:
                        cur_max_d = d
                if ok and cur_max_d < best_max_d:
                    best_max_d = cur_max_d
                    best_c = c
            if best_c is None:
                clusters.append({
                    "lat": u["lat"],
                    "lon": u["lon"],
                    "members": list(u["members"]),
                    "refs": set(u["refs"]),
                })
            else:
                best_c["members"].extend(u["members"])
                best_c["refs"].update(u["refs"])
                m = best_c["members"]
                best_c["lat"] = sum(x["lat"] for x in m) / len(m)
                best_c["lon"] = sum(x["lon"] for x in m) / len(m)

        # Kiểm tra đường kính nội cụm & trùng tuyến trong cụm
        max_cluster_diam_m = 0.0
        same_route_merges = 0
        for ci, c in enumerate(clusters):
            c["raw_id"] = ci
            c["name"] = pick_representative_name(c["members"])
            ms = c["members"]
            seen_refs = set()
            for s in ms:
                if s["ref"] in seen_refs:
                    same_route_merges += 1
                seen_refs.add(s["ref"])
            for i in range(len(ms)):
                for j in range(i + 1, len(ms)):
                    d = haversine_km(ms[i]["lat"], ms[i]["lon"], ms[j]["lat"], ms[j]["lon"]) * 1000.0
                    if d > max_cluster_diam_m:
                        max_cluster_diam_m = d

        # Tạo cạnh ứng viên từ từng tuyến (map theo osm_id đã gom bất khả phân)
        oid_cid = {}
        for ci, c in enumerate(clusters):
            for s in c["members"]:
                oid_cid[s["osm_id"]] = ci

        route_stop_seqs = {}
        edge_candidates = defaultdict(list)

        for rec in route_records:
            ref = rec["ref"]
            van_toc = BRT_SPEED_KMH if ref.upper().startswith("BRT") else REGULAR_SPEED_KMH
            seq = []
            for s in rec["stops"]:
                cid = oid_cid[s["osm_id"]]
                if not seq or oid_cid[seq[-1]["osm_id"]] != cid:
                    seq.append(s)
            route_stop_seqs[ref] = [oid_cid[s["osm_id"]] for s in seq]

            for i in range(len(seq) - 1):
                s1, s2 = seq[i], seq[i + 1]
                u, v = oid_cid[s1["osm_id"]], oid_cid[s2["osm_id"]]
                if u == v:
                    continue
                hav_km = haversine_km(clusters[u]["lat"], clusters[u]["lon"], clusters[v]["lat"], clusters[v]["lon"])
                if hav_km < 0.02 or hav_km > 3.0:
                    continue
                arc_diff = abs(s2["arc_km"] - s1["arc_km"])
                used_osm_way = False
                if (
                    s1["proj_dist_m"] <= 150.0
                    and s2["proj_dist_m"] <= 150.0
                    and 1.00 * hav_km <= arc_diff <= 3.5 * hav_km
                ):
                    km = round(max(arc_diff, 1.02 * hav_km), 3)
                    used_osm_way = True
                else:
                    km = max(0.15, round(1.25 * hav_km, 3))
                # Bảo đảm nhất quán h = 1.5 * D cho Astar.cpp
                phut = max(0.4, round(km / van_toc * 60.0, 2))
                if phut / hav_km < 1.55:
                    phut = round(1.55 * hav_km, 2)

                key = (min(u, v), max(u, v))
                edge_candidates[key].append({
                    "ref": ref,
                    "km": km,
                    "van_toc": van_toc,
                    "phut": phut,
                    "hav_km": hav_km,
                    "osm_way": used_osm_way,
                })

        # Gộp cạnh song song (nhất quán vận tốc BRT01 = 20.0 km/h nếu cạnh có BRT01)
        adj = defaultdict(set)
        edges = {}
        for (u, v), cands in edge_candidates.items():
            refs = sorted({c["ref"] for c in cands}, key=sort_route_key)
            tuyen_str = "-".join(refs)
            assert not looks_like_excel_date(tuyen_str), f"Excel-like date string: {tuyen_str}"
            if "BRT01" in refs:
                van_toc = BRT_SPEED_KMH
                brt_cands = [c for c in cands if c["ref"] == "BRT01"]
                best = min(brt_cands, key=lambda c: (not c["osm_way"], c["km"]))
                km = best["km"]
                phut = max(0.4, round(km / van_toc * 60.0, 2))
                osm_way = best["osm_way"]
            else:
                van_toc = REGULAR_SPEED_KMH
                best = min(cands, key=lambda c: (c["phut"], c["km"]))
                km = best["km"]
                phut = max(0.4, round(km / van_toc * 60.0, 2))
                osm_way = best["osm_way"]

            edges[(u, v)] = {
                "u": u,
                "v": v,
                "tuyen": tuyen_str,
                "km": km,
                "van_toc": van_toc,
                "phut": phut,
                "hav_km": best["hav_km"],
                "osm_way": osm_way,
            }
            adj[u].add(v)
            adj[v].add(u)

        # Tìm các thành phần liên thông
        visited = set()
        components = []
        for node in range(len(clusters)):
            if node in visited or node not in adj:
                continue
            q = deque([node])
            visited.add(node)
            comp = []
            while q:
                x = q.popleft()
                comp.append(x)
                for y in adj[x]:
                    if y not in visited:
                        visited.add(y)
                        q.append(y)
            components.append(comp)
        components.sort(key=len, reverse=True)
        main_comp = set(components[0]) if components else set()
        routes_kept = sum(
            1 for rec in route_records
            if sum(1 for cid in route_stop_seqs[rec["ref"]] if cid in main_comp) >= 2
        )
        return {
            "radius_m": radius_m,
            "clusters": clusters,
            "oid_cid": oid_cid,
            "route_stop_seqs": route_stop_seqs,
            "edges": edges,
            "components": components,
            "main_comp": main_comp,
            "routes_kept": routes_kept,
            "max_cluster_diam_m": max_cluster_diam_m,
            "same_route_merges": same_route_merges,
        }

    chosen = None
    for r_m in CLUSTER_RADII_M:
        res = run_clustering_and_graph(r_m)
        print(
            f"Try complete-linkage R={r_m:.0f}m: clusters={len(res['clusters'])}, "
            f"comps={[len(c) for c in res['components']]}, routes={res['routes_kept']}/{len(route_records)}, "
            f"max_diam={res['max_cluster_diam_m']:.1f}m, same_route_merges={res['same_route_merges']}"
        )
        if (
            len(res["components"]) == 1
            and res["routes_kept"] == len(route_records)
            and res["max_cluster_diam_m"] <= 150.0
            and res["same_route_merges"] == 0
        ):
            chosen = res
            break

    if chosen is None:
        raise RuntimeError(
            f"Could not achieve single connected component with all {len(route_records)} routes "
            f"for complete-linkage radii {CLUSTER_RADII_M}!"
        )

    chosen_radius_m = chosen["radius_m"]
    clusters = chosen["clusters"]
    route_stop_seqs = chosen["route_stop_seqs"]
    edges = chosen["edges"]
    components = chosen["components"]
    main_comp = chosen["main_comp"]
    max_cluster_diam_m = chosen["max_cluster_diam_m"]
    same_route_merges = chosen["same_route_merges"]

    print(
        f"Selected R={chosen_radius_m:.0f}m: {len(all_raw_stops)} raw stops -> {len(clusters)} unique clusters "
        f"(max_diam={max_cluster_diam_m:.1f}m, same_route_merges={same_route_merges})"
    )
    print(f"Connected components: {[len(c) for c in components]} -> keeping largest ({len(main_comp)} stops)")

    # Chọn trạm gần ĐH Thăng Long nhất làm T001
    comp_list = sorted(main_comp, key=lambda ci: haversine_km(clusters[ci]["lat"], clusters[ci]["lon"], TLU_LAT, TLU_LON))
    tlu_dist_m = haversine_km(clusters[comp_list[0]]["lat"], clusters[comp_list[0]]["lon"], TLU_LAT, TLU_LON) * 1000.0
    print(f"Closest stop to ĐH Thăng Long ({TLU_LAT}, {TLU_LON}): '{clusters[comp_list[0]]['name']}' ({tlu_dist_m:.0f} m)")

    # Gán nhãn rõ nếu cụm gần nhất trong vòng 500 m
    if tlu_dist_m <= 500.0 and "thăng long" not in clusters[comp_list[0]]["name"].lower():
        clusters[comp_list[0]]["name"] = f"{clusters[comp_list[0]]['name']} (ĐH Thăng Long)"

    # Đảm bảo 100% tên chuẩn hóa (giống hash.cpp) là duy nhất
    seen_norm = defaultdict(int)
    old_to_code = {}
    final_stops = []
    for idx, ci in enumerate(comp_list, start=1):
        code = f"T{idx:03d}"
        old_to_code[ci] = code
        raw_name = lam_sach_ten(clusters[ci]["name"])
        norm = chuan_hoa_ten(raw_name)
        seen_norm[norm] += 1
        if seen_norm[norm] > 1:
            final_name = f"{raw_name} ({seen_norm[norm]})"
            # đảm bảo sau khi thêm hậu tố cũng không trùng
            while chuan_hoa_ten(final_name) in seen_norm and final_name != raw_name:
                seen_norm[norm] += 1
                final_name = f"{raw_name} ({seen_norm[norm]})"
            seen_norm[chuan_hoa_ten(final_name)] = 1
        else:
            final_name = raw_name
        lat = round(clusters[ci]["lat"], 6)
        lon = round(clusters[ci]["lon"], 6)
        km_tlu = round(haversine_km(lat, lon, TLU_LAT, TLU_LON) * 1.25, 2)
        phut_tlu = round(km_tlu / REGULAR_SPEED_KMH * 60.0, 2)
        if idx == 1:
            km_tlu, phut_tlu = 0.0, 0.0
        final_stops.append({
            "ma": code,
            "ten": final_name,
            "vido": lat,
            "kinhdo": lon,
            "km_tlu": km_tlu,
            "phut_tlu": phut_tlu,
            "old_id": ci,
        })

    # Kiểm tra trùng tên chuẩn hóa
    norms = [chuan_hoa_ten(s["ten"]) for s in final_stops]
    assert len(norms) == len(set(norms)), "Duplicate normalized station names detected!"

    # Lọc cạnh thuộc main_comp
    final_edges = []
    for (u, v), e in sorted(edges.items(), key=lambda kv: (old_to_code.get(kv[0][0], "ZZZ"), old_to_code.get(kv[0][1], "ZZZ"))):
        if u in main_comp and v in main_comp:
            cu, cv = old_to_code[u], old_to_code[v]
            if cu > cv:
                cu, cv = cv, cu
            final_edges.append({
                "a": cu,
                "b": cv,
                "tuyen": e["tuyen"],
                "km": e["km"],
                "van_toc": e["van_toc"],
                "phut": e["phut"],
                "hav_km": e["hav_km"],
                "osm_way": e["osm_way"],
            })

    # Kiểm tra lại điều kiện nhất quán A* sau khi làm tròn tọa độ
    stop_by_code = {s["ma"]: s for s in final_stops}
    ratios = []
    for e in final_edges:
        sa, sb = stop_by_code[e["a"]], stop_by_code[e["b"]]
        hav = haversine_km(sa["vido"], sa["kinhdo"], sb["vido"], sb["kinhdo"])
        ratio = e["phut"] / max(hav, 1e-9)
        if ratio < 1.55:
            e["phut"] = round(1.55 * hav, 2)
            ratio = e["phut"] / max(hav, 1e-9)
        ratios.append(ratio)

    # Lọc tuyến có >= 2 trạm trong main_comp
    final_routes = []
    for rec in route_records:
        ref = rec["ref"]
        codes = [old_to_code[ci] for ci in route_stop_seqs[ref] if ci in main_comp]
        # Loại trùng liên tiếp lần nữa nếu cần
        dedup = []
        for c in codes:
            if not dedup or dedup[-1] != c:
                dedup.append(c)
        if len(dedup) >= 2:
            final_routes.append({
                "ma_tuyen": ref,
                "rel_id": rec["rel_id"],
                "name": rec["name"],
                "tram": dedup,
                "polylines": rec["polylines"],
            })

    # Ghi tram.csv
    tram_path = os.path.join(OUT_DIR, "tram.csv")
    with open(tram_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("ma_tram,ten_tram,vi_do,kinh_do,km_den_DH_Thang_Long,phut_den_DH_Thang_Long\n")
        for s in final_stops:
            f.write(f"{s['ma']},{s['ten']},{s['vido']},{s['kinhdo']},{s['km_tlu']},{s['phut_tlu']}\n")

    # Ghi canh.csv
    canh_path = os.path.join(OUT_DIR, "canh.csv")
    with open(canh_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("ma_tram_a,ma_tram_b,tuyen,khoang_cach_km,van_toc_kmh,thoi_gian_phut\n")
        for e in final_edges:
            f.write(f"{e['a']},{e['b']},{e['tuyen']},{e['km']},{e['van_toc']},{e['phut']}\n")

    # Ghi tuyen.csv
    tuyen_path = os.path.join(OUT_DIR, "tuyen.csv")
    with open(tuyen_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("ma_tuyen,danh_sach_tram\n")
        for r in final_routes:
            f.write(f"{r['ma_tuyen']},{'|'.join(r['tram'])}\n")

    # Ghi osm_route_geometries.json
    geom_data = [
        {
            "ma_tuyen": r["ma_tuyen"],
            "rel_id": r["rel_id"],
            "name": r["name"],
            "tram": r["tram"],
            "polylines": r["polylines"],
        }
        for r in final_routes
    ]
    with open(GEOM_OUT, "w", encoding="utf-8") as f:
        json.dump(geom_data, f, ensure_ascii=False)

    osm_used = sum(1 for e in final_edges if e["osm_way"])
    # Kiểm tra chéo tuyen.csv <-> canh.csv
    edge_pairs_map = {(e["a"], e["b"]): e for e in final_edges}
    edge_pairs_set = set(edge_pairs_map.keys())
    tuyen_pairs_set = set()
    missing_tuyen_to_canh = []
    for r in final_routes:
        st = r["tram"]
        for i in range(len(st) - 1):
            pair = (min(st[i], st[i + 1]), max(st[i], st[i + 1]))
            tuyen_pairs_set.add(pair)
            if pair not in edge_pairs_set:
                missing_tuyen_to_canh.append((r["ma_tuyen"], i, st[i], st[i + 1]))
    missing_canh_to_tuyen = sorted(edge_pairs_set - tuyen_pairs_set)
    brt_edges = [e for e in final_edges if "BRT01" in e["tuyen"].split("-")]
    brt_shared = [e for e in brt_edges if "-" in e["tuyen"]]
    brt_bad_speed = [
        e for e in brt_edges
        if e["van_toc"] != BRT_SPEED_KMH or abs(e["phut"] - max(0.4, round(e["km"] / BRT_SPEED_KMH * 60.0, 2))) > 0.011
    ]
    non_brt_bad_speed = [
        e for e in final_edges
        if "BRT01" not in e["tuyen"].split("-")
        and (e["van_toc"] != REGULAR_SPEED_KMH or abs(e["phut"] - max(0.4, round(e["km"] / REGULAR_SPEED_KMH * 60.0, 2))) > 0.011)
    ]

    print("\n=== SUMMARY ===")
    print(f"Stops (tram.csv):   {len(final_stops)}")
    print(f"Edges (canh.csv):   {len(final_edges)} ({osm_used}/{len(final_edges)} = {100*osm_used/len(final_edges):.1f}% measured directly on OSM road ways)")
    print(f"Routes (tuyen.csv): {len(final_routes)}")
    print(f"Clustering:         complete-linkage R={chosen_radius_m:.0f}m, max_cluster_diam_m={max_cluster_diam_m:.1f}m, same_route_merges={same_route_merges}")
    print(f"T001:               {final_stops[0]['ma']} '{final_stops[0]['ten']}' ({final_stops[0]['vido']}, {final_stops[0]['kinhdo']}), km_TLU={final_stops[0]['km_tlu']}, phut_TLU={final_stops[0]['phut_tlu']}")
    dinh_cong = [s for s in final_stops if "định công thượng" in s["ten"].lower()]
    print(f"Dinh Cong Thuong:   {[(s['ma'], s['ten']) for s in dinh_cong]}")
    print(f"Missing tuyen->canh: {len(missing_tuyen_to_canh)} {missing_tuyen_to_canh}")
    print(f"Missing canh->tuyen: {len(missing_canh_to_tuyen)} {missing_canh_to_tuyen}")
    print(f"Speed check:        regular={REGULAR_SPEED_KMH} km/h (bad={len(non_brt_bad_speed)}), BRT01={BRT_SPEED_KMH} km/h (bad={len(brt_bad_speed)})")
    print(f"BRT01 edges:        {len(brt_edges)} total, {len(brt_shared)} shared: {[(e['a'], e['b'], e['tuyen'], e['km'], e['van_toc'], e['phut']) for e in brt_shared]}")
    print(f"Ratio phut/km_chimbay: min={min(ratios):.3f}, avg={sum(ratios)/len(ratios):.3f}, max={max(ratios):.3f} (all > 1.50? {all(r > 1.5 for r in ratios)})")
    print(f"Outputs written to: {OUT_DIR}")


if __name__ == "__main__":
    main()
