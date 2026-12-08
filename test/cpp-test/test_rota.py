"""ROTA regression tests. Python 3 standard library only.
Run from any directory: python test/cpp-test/test_rota.py cpp/rota.exe
Optional second argument: directory containing historical expected CSV files.
"""
import csv
import datetime
import pathlib
import subprocess
import sys
import tempfile
import unittest

HERE = pathlib.Path(__file__).resolve().parent
EXE = pathlib.Path(sys.argv.pop(1)).resolve() if len(sys.argv) > 1 else HERE.parent.parent / 'cpp' / 'rota.exe'
EXPECTED = pathlib.Path(sys.argv.pop(1)).resolve() if len(sys.argv) > 1 else HERE.parent.parent / 'original-PRIMOS' / 'output'


def read_csv(path):
    with path.open(encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f))


def config(start='2027-01-04', end='2027-01-04', rotation=1, staff=('Alice', 'Bob'), sites=('Office',), visits=((1, 'MON', 'AM', 1),), holidays=()):
    rows = [('ROTA', 1), ('title', 'Test rota'), ('start', start), ('end', end), ('rotation', rotation)]
    rows += [('staff', n) for n in staff] + [('site', n) for n in sites]
    rows += [('holiday', h) for h in holidays] + [('visit', *v) for v in visits]
    return ''.join('\t'.join(map(str, row)) + '\n' for row in rows)


class RotaTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = pathlib.Path(self.temp.name)
        self.text = self.root / 'report.txt'
        self.csv = self.root / 'report.csv'

    def run_config(self, data, valid=True):
        for path in (self.text, self.csv):
            if path.exists(): path.unlink()
        p = self.root / 'config.tsv'
        p.write_text(data, encoding='utf-8')
        result = subprocess.run([str(EXE), '--generate', str(p), str(self.text), str(self.csv)], capture_output=True, text=True, timeout=15)
        if valid:
            self.assertEqual(result.returncode, 0, result.stderr)
            return read_csv(self.csv), result.stderr
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertIn('Error:', result.stderr)
        self.assertFalse(self.text.exists())
        self.assertFalse(self.csv.exists())
        return result

    def historical(self, name):
        actual, _ = self.run_config((HERE / (name + '.tsv')).read_text())
        expected = read_csv(EXPECTED / (name + '_expected.csv'))
        self.assertEqual(len(actual), 55)
        self.assertEqual(sum(bool(v) for row in actual for k,v in row.items() if k not in ('date','status')), 176)
        self.assertTrue(all(not row.pop('status') for row in actual))
        self.assertEqual(actual, expected)

    def test_summer_1987(self): self.historical('summer_1987')
    def test_spring_1988(self): self.historical('spring_1988')

    def test_leap_dates(self):
        for year in (2000, 2028):
            date = f'{year}-02-29'
            self.run_config(config(start=date, end=date))
        for year in (1900, 2100):
            date = f'{year}-02-29'
            self.run_config(config(start=date, end=date), False)

    def test_calendar_against_datetime(self):
        start = datetime.date(1984, 1, 1)
        end = datetime.date(1999, 12, 31)
        visits = tuple((1, day, 'AM', 1) for day in ('MON','TUE','WED','THU','FRI','SAT','SUN'))
        rows, _ = self.run_config(config(start=start.isoformat(), end=end.isoformat(), visits=visits))
        report_rows = [line.split()[:2] for line in self.text.read_text().splitlines() if line[:4].isdigit()]
        expected = [start + datetime.timedelta(days=i) for i in range((end-start).days+1)]
        weekdays = ('MON','TUE','WED','THU','FRI','SAT','SUN')
        self.assertEqual(len(rows), 5844)
        self.assertEqual([row['date'] for row in rows], [d.isoformat() for d in expected])
        self.assertEqual(report_rows, [[d.isoformat(), weekdays[d.weekday()]] for d in expected])

    def test_invalid_dates(self):
        for d in ('2027-04-31','0000-01-01','2027-1-01','2027-01-00','2027-13-01'):
            self.run_config(config(start=d, end=d), False)
        self.run_config(config(start='2027-01-05'), False)
        self.run_config(config(holidays=('2027-01-05',)), False)

    def test_date_limits(self):
        rows,_=self.run_config(config(start='0001-01-01',end='0001-01-01'))
        self.assertEqual(rows[0]['Office_AM'],'Alice')
        rows,_=self.run_config(config(start='9999-12-31',end='9999-12-31'))
        self.assertEqual(rows[0]['date'],'9999-12-31')
        self.assertIn('FRI',self.text.read_text())

    def test_cross_year_midweek(self):
        rows,_=self.run_config(config(start='2026-12-30', end='2027-01-05',visits=((1,'WED','AM',1),(1,'MON','AM',1))))
        self.assertEqual([r['date'] for r in rows],['2026-12-30','2026-12-31','2027-01-01','2027-01-04','2027-01-05'])
        self.assertEqual(rows[0]['Office_AM'],'Alice')
        self.assertEqual(rows[3]['Office_AM'],'Bob')

    def test_monday_holiday_rotation(self):
        rows,_=self.run_config(config(start='2027-01-01',end='2027-01-05',visits=((1,'MON','AM',1),(1,'TUE','AM',1)),holidays=('2027-01-04','2027-01-04')))
        self.assertEqual(rows[1]['status'],'BANK HOLIDAY')
        self.assertEqual(rows[1]['Office_AM'],'')
        self.assertEqual(rows[2]['Office_AM'],'Bob')

    def test_weekends(self):
        rows,_=self.run_config(config(start='2027-01-08',end='2027-01-10',visits=((1,'SAT','AM',1),),holidays=('2027-01-10',)))
        self.assertEqual(len(rows),3)
        self.assertEqual(rows[1]['Office_AM'],'Alice')
        self.assertEqual(rows[2]['status'],'BANK HOLIDAY')
        rows,_=self.run_config(config(start='2027-01-08',end='2027-01-10'))
        self.assertEqual(len(rows),1)

    def test_mixed_sessions(self):
        rows,_=self.run_config(config(end='2027-01-05',visits=((1,'MON','AM',1),(1,'MON','PM',2),(1,'TUE','PM',1))))
        self.assertEqual([rows[0]['Office_AM'],rows[0]['Office_PM'],rows[1]['Office_AM'],rows[1]['Office_PM']],['Alice','Bob','','Alice'])

    def test_invalid_visits(self):
        for visits in (((1,'MON','AM',1),(2,'MON','AM',1)),((1,'MON','AM',3),),((1,'MON','AM',1),(1,'MON','AM',2)),((3,'MON','AM',1),),((1,'MON','XX',1),),((1,'XXX','AM',1),),()):
            self.run_config(config(sites=('Office','Branch'),visits=visits),False)

    def test_invalid_names_rotation_and_format(self):
        for data in (config(staff=('Alice',' alice ')),config(sites=('Office','OFFICE')),config(staff=()),config(sites=()),config(rotation=2),config(rotation=-1),config().replace('rotation\t1','rotation\t1.5'),config().replace('title\tTest rota','title\t '),config().replace('ROTA\t1','ROTA\t2'),config()+'unknown\tx\n',config()+'start\t2027-01-04\n',config().replace('end\t2027-01-04\n','')):
            self.run_config(data,False)

    def test_rotation(self):
        staff=tuple('ABCDE')
        rows,w=self.run_config(config(end='2027-02-01',staff=staff,rotation=4))
        self.assertEqual([r['Office_AM'] for r in rows if r['Office_AM']],list('AEDCB'))
        self.assertFalse(w)
        rows,w=self.run_config(config(end='2027-01-25',staff=tuple('ABCD'),rotation=2))
        self.assertEqual([r['Office_AM'] for r in rows if r['Office_AM']],list('ACAC'))
        self.assertIn('Warning:',w)
        rows,_=self.run_config(config(end='2027-01-11',rotation=0))
        self.assertEqual([r['Office_AM'] for r in rows if r['Office_AM']],['Alice','Alice'])
        rows,_=self.run_config(config(staff=('Alice',),rotation=0))
        self.assertEqual(rows[0]['Office_AM'],'Alice')

    def test_long_names_csv(self):
        name='A very long name, "with quotes"'
        sites=tuple(f'Site {i}' for i in range(1,12))+('Branch, "North"',)
        rows,_=self.run_config(config(staff=(name,'Bob'),sites=sites,visits=((12,'MON','PM',1),)))
        self.assertEqual(rows[0]['Branch, "North"_PM'],name)
        self.assertIn(name,self.text.read_text(encoding='utf-8'))
        self.assertEqual(list(rows[0]),['date','Branch, "North"_PM','status'])

    def test_interactive_save_reload_failed_load(self):
        p=self.root/'original.tsv'; p.write_text(config(),encoding='utf-8')
        bad=self.root/'bad.tsv'; bad.write_text('bad',encoding='utf-8')
        saved=self.root/'saved.tsv'
        result=subprocess.run([str(EXE)],input=f'2\n{p}\n2\n{bad}\n10\n{saved}\nQ\n',text=True,capture_output=True,timeout=15)
        self.assertEqual(result.returncode,0)
        self.assertIn('Invalid configuration header',result.stdout)
        self.assertEqual(p.read_text(),saved.read_text())
        rows,_=self.run_config(saved.read_text()); self.assertEqual(rows[0]['Office_AM'],'Alice')

    def test_interactive_new_edit_export(self):
        p=self.root/'new.tsv'
        commands=['1','Test rota','2027-01-04','2027-01-04','','Alice','Bob','','Office','','', '1']+['0']*13
        commands+=['8','1','MON','PM','2','10',str(p),'12',str(self.text),str(self.csv),'Q']
        result=subprocess.run([str(EXE)],input='\n'.join(commands)+'\n',text=True,capture_output=True,timeout=15)
        self.assertEqual(result.returncode,0)
        self.assertIn('Saved.',result.stdout)
        self.assertIn('Exported.',result.stdout)
        self.assertEqual(read_csv(self.csv)[0],{'date':'2027-01-04','Office_AM':'Alice','Office_PM':'Bob','status':''})
        self.assertIn('visit\t1\tMON\tPM\t2',p.read_text())

    def edit_sites(self, commands, data):
        original = self.root / 'original.tsv'
        original.write_text(data, encoding='utf-8')
        saved = self.root / 'saved.tsv'
        commands = ['2', str(original), '6'] + commands
        commands += ['Q', '10', str(saved), '12', str(self.text), str(self.csv), 'Q']
        result = subprocess.run([str(EXE)], input='\n'.join(commands) + '\n',
                                text=True, capture_output=True, timeout=15)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn('Saved.', result.stdout)
        self.assertIn('Exported.', result.stdout)
        return saved.read_text(encoding='utf-8'), read_csv(self.csv), result.stdout

    def test_site_rename_preserves_visits(self):
        data = config(sites=('Office', 'Branch'),
                      visits=((1, 'MON', 'AM', 1), (2, 'MON', 'PM', 2)))
        saved, rows, output = self.edit_sites(['1', '2', 'New Branch'], data)
        self.assertEqual(saved, data.replace('site\tBranch\n', 'site\tNew Branch\n'))
        self.assertEqual(rows[0]['Office_AM'], 'Alice')
        self.assertEqual(rows[0]['New Branch_PM'], 'Bob')
        self.assertNotIn('Error:', output)

    def test_site_add_move_delete(self):
        data = config(sites=('Office', 'Branch', 'Store'),
                      visits=((1, 'MON', 'AM', 1), (2, 'MON', 'PM', 2),
                              (3, 'MON', 'AM', 2)))
        # Move in both directions, add an empty site, then delete Store.
        commands = ['4', '1', '3', '4', '2', '1', '2', 'Annex', '3', '1', 'y']
        saved, rows, output = self.edit_sites(commands, data)
        self.assertEqual(saved, config(sites=('Branch', 'Office', 'Annex'),
                                      visits=((1, 'MON', 'PM', 2), (2, 'MON', 'AM', 1))))
        self.assertEqual(list(rows[0]), ['date', 'Branch_PM', 'Office_AM', 'status'])
        self.assertEqual(rows[0]['Branch_PM'], 'Bob')
        self.assertEqual(rows[0]['Office_AM'], 'Alice')
        self.assertNotIn('Error:', output)

    def test_site_duplicate_and_cancelled_delete(self):
        data = config(sites=('Office', 'Branch'),
                      visits=((1, 'MON', 'AM', 1), (2, 'MON', 'PM', 2)))
        commands = ['1', '2', 'OFFICE', '2', 'branch', '3', '2', '']
        saved, rows, output = self.edit_sites(commands, data)
        self.assertEqual(saved, data)
        self.assertEqual(output.count('Duplicate site name:'), 2)
        self.assertEqual(rows[0]['Branch_PM'], 'Bob')

    def test_site_last_delete_rejected(self):
        data = config()
        saved, rows, output = self.edit_sites(['3', '1'], data)
        self.assertEqual(saved, data)
        self.assertIn('At least one site required', output)
        self.assertEqual(rows[0]['Office_AM'], 'Alice')

    def test_successful_reload_replaces_configuration(self):
        original = self.root / 'original.tsv'
        replacement = self.root / 'replacement.tsv'
        saved = self.root / 'saved.tsv'
        original.write_text(config(end='2027-01-11', sites=('Office', 'Branch'),
                                   visits=((1, 'MON', 'AM', 1), (2, 'MON', 'PM', 2)),
                                   holidays=('2027-01-04',)), encoding='utf-8')
        new_data = config(start='2027-02-01', end='2027-02-01', rotation=0,
                          staff=('Carol',), sites=('Depot',), visits=((1, 'MON', 'PM', 1),))
        replacement.write_text(new_data, encoding='utf-8')
        # Review the old report, load another file, edit it in memory, then
        # reload the same filename. No old settings or edits should remain.
        commands = ['2', str(original), '11', '2', str(replacement), '6',
                    '1', '1', 'Temporary', 'Q', '2', str(replacement),
                    '10', str(saved), '12', str(self.text), str(self.csv), 'Q']
        result = subprocess.run([str(EXE)], input='\n'.join(commands) + '\n',
                                text=True, capture_output=True, timeout=15)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn('BANK HOLIDAY', result.stdout)
        self.assertEqual(result.stdout.count('Loaded.'), 3)
        self.assertNotIn('Error:', result.stdout)
        self.assertEqual(saved.read_text(encoding='utf-8'), new_data)
        self.assertEqual(read_csv(self.csv), [{'date': '2027-02-01',
                         'Depot_PM': 'Carol', 'status': ''}])

    def test_overwrite_protection(self):
        self.run_config(config()); before=self.text.read_bytes()
        result=subprocess.run([str(EXE),'--generate',str(self.root/'config.tsv'),str(self.text),str(self.csv)],capture_output=True,text=True)
        self.assertEqual(result.returncode,1); self.assertEqual(self.text.read_bytes(),before)

    def test_repeatability_and_bom(self):
        a,_=self.run_config(config()); b,_=self.run_config('\ufeff'+config().replace('\n','\r\n'))
        self.assertEqual(a,b)

if __name__=='__main__':
    unittest.main(verbosity=2)
