#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Decide which calculated policies to package, using ROM-derived costs.

Compare corresponding room allocations, never unrelated randomized plays.
Keep both objectives unless the one-input tolerance has a valid contract.
"""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent
OBJECTIVES = ['highest-score', 'shortest']


def decide(game, table, proofs):
    if table['kind']=='ArcadeI86Policy':
        return dict(objectives=OBJECTIVES[:],contract='Bounded score policy and separate shortest-input policy')
    if table.get('certificate',{}).get('allocation_ranges'):
        extra=max(row['max_extra_inputs'] for row in table['certificate']['allocation_ranges'])
        return dict(objectives=OBJECTIVES[:1] if extra<=1 else OBJECTIVES[:],max_extra_inputs=extra,contract='Paired costs for every ROM room allocation')
    if table['kind'] == 'ArcadeEuroRule':
        certificate = table['certificate']
        values = certificate['values']
        same = certificate['room_queue_independent'] and (
            values['fewest'] == values['fewest_at_score'])
        return dict(objectives=OBJECTIVES[:1] if same else OBJECTIVES[:],
                    max_extra_inputs=0 if same else None,
                    contract='Equal room input potentials for any ROM-created queue')
    if table['kind'] == 'ArcadeCostRule':
        gaps = []
        for path in sorted(Path(proofs).glob(game+'-*-proof.json')):
            values = json.loads(path.read_text())['values']
            for v in values if isinstance(values, list) else [values]:
                gaps.append(v['fewest_at_score'][0]-v['fewest'][0])
        if not gaps:
            raise ValueError('Missing contextual policy proof: '+game)
        # A differing best-case input count alone does not certify the entire
        # randomized support. Retain both if no queue-equivalence contract exists.
        return dict(objectives=OBJECTIVES[:], initial_input_gaps=gaps,
                    contract='Contextual objectives retained independently')
    if game in ('dle20','dle21'):
        initial = json.loads((ROOT/'proof-inputs/dle-scheduler.json').read_text())['initial']
        gap = initial['fewest_at_score']-initial['fewest']
        return dict(objectives=OBJECTIVES[:], initial_input_gaps=[gap],
                    contract='Authored chapter objectives retained independently')
    support = json.loads((ROOT/'proof-inputs/us-selectors.json').read_text())
    case = next((c for c in support['cases'] if c['game'] == game), None)
    if case is None:
        return dict(objectives=OBJECTIVES[:], max_extra_inputs=None,
                    contract='No certified one-input room-allocation comparison')
    proof = table['certificate'];graph = proof['graph'];values = proof['values']
    gap = {state[0]: values['fewest_at_score'][u]-values['fewest'][u]
           for u, state in enumerate(graph['states'])
           if state[1] == 0 and values['fewest'][u] is not None}
    # Original-room history bits persist across all three visits. Optional
    # rooms can replace a choice but cannot make an original room repeat.
    for selectors in case['selector_tables']:
        for row in selectors['rows']:
            for (choice, mask, _), _seed in row['support']:
                if choice < 3 and (row['mask'] & (1 << choice) or
                                  mask != row['mask'] | (1 << choice)):
                    raise ValueError('Original room can repeat: '+game)
    offset = 42 if game in ('lair_e', 'lair_f') else 40
    extra = 0
    for group in range(1, 13):
        for root in case['descriptors'][str(group)]['scenes']:
            pair = [gap[root], gap[root+offset]]
            if min(pair) < 0:
                raise ValueError('Invalid input-cost dominance')
            extra += max(pair)
    # The final group visits its three distinct hard rooms once each.
    extra += sum(gap[root+offset] for root in case['descriptors']['13']['scenes'])
    if any(gap.get(root, 0) for root in range(80, 85)):
        return dict(objectives=OBJECTIVES[:], max_extra_inputs=None,
                    contract='Optional-room input differences need a separate contract')
    return dict(objectives=OBJECTIVES[:1] if extra <= 1 else OBJECTIVES[:],
                max_extra_inputs=extra,
                contract='Monotone ROM room histories; each original-room slot used at most once')


def runtime_table(table):
    """Prune only after both complete rankings have been calculated/audited."""
    retained = table['retention']['objectives']
    used = sorted({i for objective in retained for i in table['orders'][objective]})
    index = {old: new for new, old in enumerate(used)}
    return dict(kind=table['kind'], rules=[table['rules'][i] for i in used],
                orders={o: [index[i] for i in table['orders'][o]] for o in retained})


def java_catalog(tables):
    games = [game for game, t in sorted(tables.items()) if 'shortest' in t['retention']['objectives']]
    condition = ' || '.join('"'+game+'".equals(game)' for game in games) or 'false'
    return '''/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
// Generated by cost_runtime.py from the retained ROM policies.
package org.hypseus.android;

final class MovePolicyCatalog {
    private MovePolicyCatalog() { }
    static boolean hasCalculated(String game) {
        return CALCULATED_CONDITION;
    }
    static boolean hasFewest(String game) {
        return %s;
    }
}
'''.replace('CALCULATED_CONDITION',' || '.join('"'+g+'".equals(game)' for g in sorted(tables)) or 'false') % condition
