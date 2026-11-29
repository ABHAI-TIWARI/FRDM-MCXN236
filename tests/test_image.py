"""Catch ROM-facing image corruption independently of the build commands."""
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from verify_image import verify_image


class ImageValidationTests(unittest.TestCase):
    def setUp(self):
        self.image = bytearray(0x500)
        for index in range(172):
            struct.pack_into("<I", self.image, index * 4, 0x401)
        for offset, value in [(0, 0x20038000), (0x20, len(self.image)),
                              (0x24, 0), (0x28, 0), (0x34, 0)]:
            struct.pack_into("<I", self.image, offset, value)

    def change_word(self, offset, value):
        struct.pack_into("<I", self.image, offset, value)

    def test_valid_plain_image(self):
        self.assertEqual(verify_image(self.image)["vectors"], 172)

    def test_bad_stack(self):
        for value in [0x20040000, 0x20000000, 0x20037FFC]:
            with self.subTest(value=value):
                self.change_word(0, value)
                with self.assertRaisesRegex(ValueError, "MSP"):
                    verify_image(self.image)

    def test_missing_thumb_bit(self):
        self.change_word(4, 0x400)
        with self.assertRaisesRegex(ValueError, "Thumb"):
            verify_image(self.image)

    def test_truncated_runtime_data(self):
        with self.assertRaisesRegex(ValueError, "length"):
            verify_image(self.image[:-4])

    def test_unimplemented_external_vector(self):
        self.change_word(171 * 4, 0)
        with self.assertRaisesRegex(ValueError, "Vector 171"):
            verify_image(self.image)

    def test_handler_outside_image(self):
        self.change_word(15 * 4, 0x100001)
        with self.assertRaisesRegex(ValueError, "outside"):
            verify_image(self.image)

    def test_wrong_image_type(self):
        self.change_word(0x24, 2)
        with self.assertRaisesRegex(ValueError, "type-0"):
            verify_image(self.image)

    def test_missing_vectors(self):
        with self.assertRaises(ValueError):
            verify_image(self.image[:0x40])


if __name__ == "__main__":
    unittest.main()
