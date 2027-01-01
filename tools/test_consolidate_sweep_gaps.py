import json
import hashlib
import unittest
from pathlib import Path
from tools.consolidate_sweep_gaps import SWEEPS, SUPPLEMENTS, consolidate, markdown


class ConsolidationTest(unittest.TestCase):
    def test_published_register_matches_every_inventory(self):
        reports = Path(__file__).resolve().parents[1] / 'reports'
        source = reports / 'generated' / 'sweeps'
        # Reconcile parent identities before trusting the published totals.
        result = consolidate((key, (source / (key + '.json')).read_bytes())
                             for key in SWEEPS + SUPPLEMENTS)
        for path, text in ((source / 'gaps.json', json.dumps(result, indent=2) + '\n'),
                           (reports / 'FULL_PORT_GAP_REGISTER.md', markdown(result))):
            with self.subTest(path=path.name):
                self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(),
                                 hashlib.sha256(text.encode('utf-8')).hexdigest(),
                                 'Regenerate with python3 -m tools.consolidate_sweep_gaps')

    def test_camera_binding_partition(self):
        value = {'total': 1, 'counts': {'unknown': 1}, 'binding_count': 15,
                 'rows': [{'status': 'unknown', 'map': 'M09.mix', 'binding_count': 15}]}
        result = consolidate([('m09_camera_bindings', json.dumps(value).encode())])
        self.assertEqual(result['counts'], {'unknown': 1})
        self.assertEqual(result['rows'][0]['cluster'], 'scripts')
        value['binding_count'] = 16
        with self.assertRaisesRegex(ValueError, 'binding partition'):
            consolidate([('m09_camera_bindings', json.dumps(value).encode())])

    def test_compiler_diagnostic_partition(self):
        value = {'total': 1, 'counts': {'unknown': 1},
                 'diagnostic_counts': {'-Wuninitialized': 1},
                 'rows': [{'status': 'unknown', 'name': 'probe.cpp',
                           'diagnostic_counts': {'-Wuninitialized': 1},
                           'review_candidates': [{'status': 'unknown', 'option': '-Wuninitialized'}]}]}
        result = consolidate([('script_compiler_diagnostics', json.dumps(value).encode())])
        self.assertEqual(result['counts'], {'unknown': 2})
        self.assertTrue(all(row['cluster'] == 'scripts' for row in result['rows']))
        value['diagnostic_counts'] = {}
        with self.assertRaisesRegex(ValueError, 'diagnostic partition'):
            consolidate([('script_compiler_diagnostics', json.dumps(value).encode())])

    def test_portability_surface_and_nested_candidates(self):
        value = {'total':1,'counts':{'unknown':1},'dsp_units':1,'directory_headers':0,
                 'staged_present':1,'original_categories':{'integer_cast':1},'staged_categories':{},
                 'rows':[{'status':'unknown','surface':'dsp_unit','staged_present':True,
                          'original_findings':[{'category':'integer_cast','status':'unknown'}],
                          'staged_findings':[]}]}
        result = consolidate([('script_portability',json.dumps(value).encode())])
        self.assertEqual(result['counts'],{'unknown':2})
        self.assertTrue(all(r['cluster']=='scripts' for r in result['rows']))
        value['original_categories']={}
        with self.assertRaisesRegex(ValueError,'category partition'):
            consolidate([('script_portability',json.dumps(value).encode())])

    def test_dispatch_dependency_partition_retains_unknown(self):
        value = {'total': 1, 'counts': {'unknown': 1}, 'unique_engine_commands': ['Find_Object'],
                 'rows': [{'title': 'Destroy_Object', 'status': 'unknown',
                           'command_calls': [{'name': 'Find_Object'}]}]}
        result = consolidate([('cinematic_dispatch_dependencies', json.dumps(value).encode())])
        self.assertEqual(result['rows'][0]['cluster'], 'scripts')
        self.assertEqual(result['rows'][0]['label'], 'Destroy_Object')
        self.assertEqual(result['counts'], {'unknown': 1})
        value['unique_engine_commands'] = []
        with self.assertRaisesRegex(ValueError, 'command partition'):
            consolidate([('cinematic_dispatch_dependencies', json.dumps(value).encode())])

    def test_command_join_rejects_stale_parent(self):
        parent = json.dumps({'total': 0, 'counts': {}, 'rows': []}).encode()
        child = {'total': 0, 'counts': {}, 'rows': [], 'commands_with_port_candidates': 0,
                 'matched_call_names': 0,
                 'parent_sha256': {'command_bodies': hashlib.sha256(parent).hexdigest()}}
        inputs = [('script_command_bodies', parent)]
        self.assertEqual(consolidate(inputs + [('script_command_port_dependencies', json.dumps(child).encode())])['total'], 0)
        child['parent_sha256']['command_bodies'] = 'stale'
        with self.assertRaisesRegex(ValueError, 'stale parent'):
            consolidate(inputs + [('script_command_port_dependencies', json.dumps(child).encode())])

    def test_host_command_table_execution_partition(self):
        value = {'total': 1, 'nonnull': 1, 'assigned_name_matches': 1,
                 'arm_function_signatures_retained': 1,
                 'rows': [{'status': 'unknown', 'nonnull': True,
                           'assigned_name_match': True, 'arm_function_signature_retained': True}]}
        self.assertEqual(consolidate([('host_script_command_table', json.dumps(value).encode())])['counts'], {'unknown': 1})
        value['nonnull'] = 0
        with self.assertRaisesRegex(ValueError, 'execution partition'):
            consolidate([('host_script_command_table', json.dumps(value).encode())])

    def test_load_destinations_parse_partition(self):
        value={'total':1,'counts':{'unknown':1},'parse_complete':1,
               'rows':[{'status':'unknown','parse_complete':True}]}
        self.assertEqual(consolidate([('script_load_destinations',json.dumps(value).encode())])['rows'][0]['cluster'],'scripts')
        value['parse_complete']=0
        with self.assertRaisesRegex(ValueError,'partition'):
            consolidate([('script_load_destinations',json.dumps(value).encode())])

    def test_parameter_surface_separates_definitions(self):
        value={'total':1,'counts':{'unknown':1},'categories':{'outside_live_body_read_inventory':1},
               'syntax_kinds':{'definition_candidate':1},
               'rows':[{'status':'unknown','coverage':'outside_live_body_read_inventory','syntax_kind':'definition_candidate'}]}
        result=consolidate([('script_parameter_surface',json.dumps(value).encode())])
        self.assertEqual(result['rows'][0]['cluster'],'scripts')
        value['syntax_kinds']={}
        with self.assertRaisesRegex(ValueError,'partition'):
            consolidate([('script_parameter_surface',json.dumps(value).encode())])

    def test_host_parameter_execution_receipt_partition(self):
        value={'total':1,'matched':1,'rows':[{'status':'unknown','matches':True}]}
        result=consolidate([('host_script_parameters',json.dumps(value).encode())])
        self.assertEqual(result['rows'][0]['cluster'],'scripts')
        value['matched']=0
        with self.assertRaisesRegex(ValueError,'partition'):
            consolidate([('host_script_parameters',json.dumps(value).encode())])

    def test_parameter_read_partition_and_maps(self):
        value={'total':1,'counts':{'unknown':1},'categories':{'literal_name_absent':1},
               'rows':[{'status':'unknown','category':'literal_name_absent','affected_maps':['M05.mix']}]}
        result=consolidate([('script_parameter_reads',json.dumps(value).encode())])
        self.assertEqual(result['rows'][0]['affected_missions_modes'],['M05.mix'])
        self.assertEqual(result['rows'][0]['cluster'],'scripts')
        value['categories']={}
        with self.assertRaisesRegex(ValueError,'partition'):
            consolidate([('script_parameter_reads',json.dumps(value).encode())])

    def test_script_parameter_categories_partition(self):
        receipt={'total':1,'counts':{'unknown':1},'bindings':2,
                 'categories':{'equal_count':1,'excess_values':1},
                 'rows':[{'status':'unknown','bindings':2,
                          'categories':{'equal_count':1,'excess_values':1},'leads':[{}]}]}
        result=consolidate([('live_script_parameters',json.dumps(receipt).encode())])
        self.assertEqual(result['rows'][0]['cluster'],'scripts')
        receipt['rows'][0]['leads']=[]
        with self.assertRaisesRegex(ValueError,'partition'):
            consolidate([('live_script_parameters',json.dumps(receipt).encode())])

    def test_prototype_registry_duplicate_chunks_rejected(self):
        receipt={'total':1,'matched':1,'rows':[{'chunk_id':0,'lookup_matches':True,'status':'unknown'}]}
        result=consolidate([('host_prototype_registry',json.dumps(receipt).encode())])
        self.assertEqual(result['rows'][0]['cluster'],'link')
        receipt['rows'].append(receipt['rows'][0].copy())
        receipt.update(total=2,matched=2)
        with self.assertRaisesRegex(ValueError,'partition'):
            consolidate([('host_prototype_registry',json.dumps(receipt).encode())])

    def test_network_custom_factory_partition_and_cluster(self):
        receipt={'total':1,'matched':1,'rows':[{'class_id':1,'matches':True,'status':'unknown'}],
                 'live_ids':[1,2],'live_factory_count':2,'live_non_template_ids':[2]}
        result=consolidate([('host_network_registry',json.dumps(receipt).encode())])
        self.assertEqual(result['rows'][0]['cluster'],'link')
        receipt['live_non_template_ids']=[]
        with self.assertRaisesRegex(ValueError,'partition'):
            consolidate([('host_network_registry',json.dumps(receipt).encode())])

    def test_live_script_registry_and_binding_partitions(self):
        registry={'total':1,'counts':{'unknown':1},'registry_count':1,
                  'registry_entries':[{'name':'A'}], 'matched_candidates':1,
                  'unmatched_candidates':0,'rows':[{'status':'unknown','name_matches':True,'found':True}]}
        data=json.dumps(registry).encode()
        bindings={'total':1,'counts':{'unknown':1},'registry_sha256':hashlib.sha256(data).hexdigest(),
                  'totals':{'bindings':2,'registered_bindings':1,'unregistered_bindings':1},
                  'rows':[{'map':'M11.mix','status':'unknown','bindings':2,
                           'registered_bindings':1,'unregistered_bindings':1,'missing':[{'name':'B'}]}]}
        result=consolidate([('host_script_registry',data),('live_script_bindings',json.dumps(bindings).encode())])
        self.assertEqual(result['total'],2)
        self.assertEqual({r['cluster'] for r in result['rows']},{'link','scripts'})
        bindings['rows'][0]['unregistered_bindings']=0
        with self.assertRaisesRegex(ValueError,'partition'):
            consolidate([('live_script_bindings',json.dumps(bindings).encode())])

    def test_missing_caller_maps_and_parent_identity(self):
        parent={'total':0,'counts':{},'rows':[]}
        data=json.dumps(parent).encode()
        child={'total':1,'counts':{'unknown':1},'rows':[{
            'status':'unknown','affected_maps':['M01.mix','M02.mix']}],
            'inventory_sha256':hashlib.sha256(data).hexdigest()}
        result=consolidate([('definition_instances',data),
                            ('missing_definition_callers',json.dumps(child).encode())])
        self.assertEqual(result['rows'][0]['affected_missions_modes'],['M01.mix','M02.mix'])
        child['inventory_sha256']='stale'
        with self.assertRaisesRegex(ValueError,'stale parent'):
            consolidate([('definition_instances',data),
                         ('missing_definition_callers',json.dumps(child).encode())])

    def test_definition_reference_edge_partition(self):
        value={'total':1,'counts':{'unknown':1},'rows':[{
            'map':'M01.mix','status':'unknown','typed_reference_fields':2,
            'edge_counts':{'absent_target':1,'present_target':1}}]}
        result=consolidate([('definition_instances',json.dumps(value).encode())])
        self.assertEqual(result['total'],1)
        value['rows'][0]['typed_reference_fields']=3
        with self.assertRaisesRegex(ValueError,'edge partition'):
            consolidate([('definition_instances',json.dumps(value).encode())])

    def test_definition_closure_partition_and_registry_parent(self):
        host={'total':1,'matched':1,'rows':[{'status':'unknown','matches':True}]}
        data=json.dumps(host).encode()
        child={'rows':[{'status':'unknown','definition_class_ids':[99],
                        'class_id_mapping_ambiguous':False}],
               'totals':{'persistence_ids':1,'mapped':1,'unmapped':0,'ambiguous':0},
               'inputs':[{'source':'reports/generated/sweeps/host_definition_registry.json',
                          'sha256':hashlib.sha256(data).hexdigest()}]}
        result=consolidate([('host_definition_registry',data),
                            ('database_definition_closure',json.dumps(child).encode())])
        self.assertEqual(result['total'],2)
        self.assertTrue(all(r['cluster']=='link' for r in result['rows']))
        child['inputs'][0]['sha256']='stale'
        with self.assertRaisesRegex(ValueError,'stale registry'):
            consolidate([('host_definition_registry',data),
                         ('database_definition_closure',json.dumps(child).encode())])

    def test_fvf_renderer_cluster_and_partition(self):
        value={'total':2,'counts':{'missing':1,'unknown':1},'admitted_layouts':1,
               'unsupported_layouts':1,'rows':[
               {'status':'missing','native_layout_admitted':False,'name':'FVF 002'},
               {'status':'unknown','native_layout_admitted':True,'name':'FVF 152'}]}
        result=consolidate([('procedural_fvf_layouts',json.dumps(value).encode())])
        self.assertTrue(all(r['cluster']=='renderer' for r in result['rows']))
        self.assertEqual(result['rows'][0]['severity'],'visual')
        value['admitted_layouts']=2
        with self.assertRaisesRegex(ValueError,'partition'):
            consolidate([('procedural_fvf_layouts',json.dumps(value).encode())])

    def test_decode_results_reconcile_and_reject_bad_partition(self):
        row={'archive':'M01.mix','status':'unknown','wave_members':2,
             'decoded_members':1,'rejected_members':1,'failures':[{'member':'bad.wav'}]}
        value={'total':1,'counts':{'unknown':1},'rows':[row],
               'totals':{k:row[k] for k in ('wave_members','decoded_members','rejected_members')}}
        result=consolidate([('wave_decode',json.dumps(value).encode())])
        self.assertEqual(result['total'],1)
        row['decoded_members']=0
        value['totals']['decoded_members']=0
        with self.assertRaisesRegex(ValueError,'partition'):
            consolidate([('wave_decode',json.dumps(value).encode())])

    def test_wave_partitions_and_nested_findings(self):
        row={'archive':'M03.mix','status':'unknown','wave_members':2,
             'formats':[{'format':None,'members':2}], 'header_finding_members':1,
             'block_finding_members':0,'findings':[{'member':'voice.wav','status':'unknown',
             'header_findings':['riff_length_outside_source'],'block_findings':[]}]}
        value={'total':1,'counts':{'unknown':1},'rows':[row],
               'totals':{k:row[k] for k in ('wave_members','header_finding_members','block_finding_members')}}
        result=consolidate([('wave_headers',json.dumps(value).encode())])
        self.assertEqual(result['total'],2)
        self.assertTrue(all(r['affected_missions_modes']==['M03.mix'] for r in result['rows']))
        row['formats'][0]['members']=1
        with self.assertRaisesRegex(ValueError,'format partition'):
            consolidate([('wave_headers',json.dumps(value).encode())])

    def test_supplement_nested_records_and_parent_identity(self):
        parent={'rows':[{'map':'M11.mix','status':'unknown','members':[
            {'status':'unknown','chunk_paths':[{'status':'unknown','chunk_path':['0x1']}]}]}],
            'totals':{'maps':1,'members':1}}
        data=json.dumps(parent).encode()
        child={'rows':[{'map':'M11.mix','status':'unknown','acceptance_open':'runtime culling'}],
               'chunk_inventory_sha256':hashlib.sha256(data).hexdigest(),'limits':['partial']}
        result=consolidate([('level_chunks',data),('spatial_presence',json.dumps(child).encode())])
        self.assertEqual(result['total'],4)
        self.assertTrue(all(r['cluster']=='retail' for r in result['rows']))
        self.assertEqual(result['inputs'][1]['coverage_risks'],['partial'])
        self.assertEqual(result['rows'][-1]['acceptance_open'],'runtime culling')
        child['chunk_inventory_sha256']='stale'
        with self.assertRaises(ValueError):
            consolidate([('level_chunks',data),('spatial_presence',json.dumps(child).encode())])

    def test_supplement_denominator_mismatch(self):
        value={'rows':[],'totals':{'maps':1,'members':0}}
        with self.assertRaises(ValueError):
            consolidate([('level_chunks',json.dumps(value).encode())])
    def test_review_is_provenance_and_conflicts_fail(self):
        data = {'total': 1, 'counts': {'missing': 1}, 'rows': [
            {'status': 'missing', 'symbol': 'D3DRS_ZBIAS', 'review': {
                'status': 'missing', 'original_owner': 'DX8Wrapper',
                'affected_scope': ['decals'], 'acceptance_open': 'native depth check'}}]}
        result = consolidate([('renderer', json.dumps(data).encode())])
        self.assertEqual(result['total'], 1)
        self.assertEqual(result['rows'][0]['original_owner'], 'DX8Wrapper')
        self.assertEqual(result['rows'][0]['review_evidence_pointer'], '/rows/0/review')
        data['rows'][0]['review']['status'] = 'unknown'
        with self.assertRaises(ValueError):
            consolidate([('renderer', json.dumps(data).encode())])

    def test_nested_unknown_and_original_filter(self):
        data = {'total': 2, 'counts': {'unknown': 1, 'original_compiled': 1},
                'rows': [{'status': 'unknown', 'map': 'M09',
                          'nested': [{'status': 'missing', 'name': 'factory'}]},
                         {'status': 'original_compiled'}]}
        result = consolidate([('retail', json.dumps(data).encode())])
        self.assertEqual(result['total'], 2)
        self.assertEqual(result['rows'][0]['inventory_pointer'], '/rows/0/nested/0')
        self.assertEqual(result['rows'][0]['affected_missions_modes'], ['M09'])
        self.assertEqual(result['rows'][1]['severity'], 'unclassified')

    def test_denominator_and_status_mismatch_fail(self):
        for data in ({'total': 2, 'rows': [], 'counts': {}},
                     {'total': 1, 'rows': [{'status': 'unknown'}], 'counts': {'missing': 1}}):
            with self.assertRaises(ValueError):
                consolidate([('scripts', json.dumps(data).encode())])
