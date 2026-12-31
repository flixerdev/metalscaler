import unittest
from command_trace import records, link


class CommandTrace(unittest.TestCase):
    def setUp(self):
        self.log = ['MS31 request 42 7 30 101 9 51', 'MS31 shown 42 7 30 51 3.125',
                    'MS31 complete 42 7 30 51 4', 'log | MS31 consumer 7 30 101 9 30 1 0 0 0']
        self.inputs = dict(pid=42, requests=[(9,21,8)], frames={21:{1}},
                           labels={21:[(1,'Committed "MS31-7-30-101-9" with 2 encoders')]},
                           objects={21:[(1,'MS31-7-30-101-9'),(1,'MS31-7-30-51')]},
                           accesses={21:[(71,81,8)]}, submissions={(21,71,81):1})

    def test_keyed_logs_and_surface(self):
        c,p,w = link(records(reversed(self.log),42), **self.inputs)
        self.assertEqual((c[0].stamp,p[0].seconds,w[0].drawable,w[0].submission),(30,3.125,51,71))

    def test_ambiguity_and_missing_edges(self):
        for log in (self.log[:-1], self.log*2, self.log+['MS31 consumer 1'],
                    [self.log[0].replace(' 51',' 52')]+self.log[1:]):
            with self.assertRaises(ValueError):
                link(records(log,42), **self.inputs)
        for k,v in (('frames',{21:{2}}), ('accesses',{21:[(71,81,9)]}),
                    ('accesses',{21:[(71,81,8)]*2}), ('submissions',{(21,71,81):2}),
                    ('labels',{21:[(1,'Committed "MS31-7-30-102-9" with 2 encoders')]})):
            with self.assertRaises(ValueError):
                link(records(self.log,42), **{**self.inputs,k:v})

    def test_require_both_command_object_labels(self):
        for labels in [[], [(1,'MS31-7-30-101-9')],
                       [(1,'MS31-7-30-101-9'),(1,'MS31-7-30-50')],
                       [(1,'MS31-7-30-101-9'),(2,'MS31-7-30-51')]]:
            with self.assertRaises(ValueError):
                link(records(self.log,42), **{**self.inputs,'objects':{21:labels}})

    def test_unexplained_second_writer(self):
        with self.assertRaises(ValueError):
            link(records(self.log,42), **{**self.inputs,'accesses':{21:[(71,81,8)],22:[(72,82,8)]}})
