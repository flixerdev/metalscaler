import unittest
from attribution import Consumer, Present, Write, attribute, anomalies, verify_pixels


class Attribution(unittest.TestCase):
    def setUp(self):
        self.trace = dict(
            pid=42, generation=7,
            requests=[(1, 21, 8), (11, 22, 8)],
            frames={21: {1}, 22: {2}},
            displays=[(5, 10, 1, 8), (15, 10, 2, 8)],
            handlers=[(6, 51, 2), (16, 52, 2)],
            consumers=[Consumer(7, 30, 101, 9, 30, 1, 0, 0, 0),
                       Consumer(7, 31, 102, 9, 31, 2, 31, 0, 16200)],
            presents=[Present(42, 7, 30, 101, 9, 51, 1.0, 4),
                      Present(42, 7, 31, 102, 9, 52, 1.00000001, 4)],
            writes=[Write(42, 21, 71, 8, 1, 7, 30, 51),
                    Write(42, 22, 72, 8, 2, 7, 31, 52)])

    def test_native_then_recovery(self):
        self.assertEqual(attribute(**self.trace), [(5, 30, 'native'), (15, 31, 'reconstructed')])
        self.trace['consumers'][0] = Consumer(7, 30, 101, 9, 30, 1, 30, 4, 16200)
        self.assertEqual(attribute(**self.trace)[0][2], 'native')

    def test_wrong_links(self):
        for name, changes in (
            ('consumers', dict(generation=8, epoch=30, serial=101, resource=8, stamp=30,
                               choice=1, ticket=30, flags=4, groups=1)),
            ('presents', dict(pid=41, generation=8, epoch=30, serial=103, resource=0,
                              drawable=51, seconds=1.1, status=5)),
            ('writes', dict(pid=41, command=21, submission=71, surface=9, frame=1,
                            generation=8, epoch=30, drawable=51))):
            a, b = self.trace[name]
            for field, value in changes.items():
                with self.subTest(field=field, name=name), self.assertRaises(ValueError):
                    attribute(**{**self.trace, name: [a, b._replace(**{field: value})]})
            for bad in ([a], [a, b, b]):
                with self.assertRaises(ValueError):
                    attribute(**{**self.trace, name: bad})

    def test_no_local_rescue_or_tail(self):
        self.trace['requests'].append((23, 23, 9))
        self.trace['frames'][23] = {3}
        with self.assertRaises(ValueError):
            attribute(**self.trace)
        self.trace['requests'].insert(1, (4, 24, 2))
        self.trace['frames'][24] = {8}
        self.trace['handlers'][0] = (6, 51, 3)
        self.trace['handlers'][1] = (7, 52, 2)
        self.assertEqual(anomalies(**{k:self.trace[k] for k in ('requests','frames','displays','handlers')}),
                         ([1], [3], [(0, [(6,51,3),(7,52,2)]), (1, [])]))
        with self.assertRaises(ValueError):
            attribute(**self.trace)

    def test_pixel_controls(self):
        native = bytes([4,5,6,7, 8,9,10,11])
        ui = bytes([1,1,1,255, 0,0,0,0])
        fx = native[:4] + bytes([1,2,3,11])
        verify_pixels('native', native, native, native, ui)
        verify_pixels('reconstructed', fx, fx, native, ui)
        for args in [('native',fx,fx,native,ui),('reconstructed',fx,native,native,ui),
                     ('reconstructed',fx,fx,native,ui[:-1]),('reconstructed',native,native,native,ui),
                     ('reconstructed',fx,fx,native,bytes(8))]:
            with self.assertRaises(ValueError):
                verify_pixels(*args)
        for i in [0,3,7]:
            actual = bytearray(fx)
            actual[i] ^= 1
            with self.assertRaises(ValueError):
                verify_pixels('reconstructed',actual,actual,native,ui)
