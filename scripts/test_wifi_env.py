import ast
from pathlib import Path
import tempfile
import unittest

from wifi_env import generate, superadmin


class WifiEnvTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path = Path(tmp.name) / ".env"

    def values(self):
        lines = generate(self.path).splitlines()[1:]
        return [ast.literal_eval("b" + line.split(" ", 2)[2]) for line in lines]

    def test_missing_and_empty(self):
        self.assertEqual(self.values(), [b"", b""])
        self.path.write_text("WIFI_SSID=\nWIFI_PASSWORD=\n")
        self.assertEqual(self.values(), [b"", b""])

    def test_quoted_and_special(self):
        self.path.write_text("# Kommentar\nWIFI_SSID=' Büro #2 '\nWIFI_PASSWORD=a=b#$%\\c!\n")
        self.assertEqual(self.values(), [" Büro #2 ".encode(), b"a=b#$%\\c!"])

    def test_superadmin(self):
        salt = bytes(range(16))
        self.assertEqual(superadmin(None, salt), b"")
        self.path.write_text("SUPERADMIN_PASSWORD=\n")
        self.assertEqual(superadmin(self.path, salt), b"")
        self.path.write_text("SUPERADMIN_PASSWORD='a:b#12345678'\n")
        key = superadmin(self.path, salt)
        self.assertEqual(len(key), 48)
        self.assertEqual(key[:16], salt)
        self.assertNotIn(b"a:b#12345678", key)
        self.assertNotEqual(key[16:], superadmin(self.path, salt[::-1])[16:])
        self.path.write_text("SUPERADMIN_PASSWORD=test1234")
        self.assertEqual(len(superadmin(self.path, salt)), 48)
        for bad in ["x"*97, "ä"*12]:
            self.path.write_text("SUPERADMIN_PASSWORD="+bad)
            with self.assertRaises(ValueError):
                superadmin(self.path, salt)

    def test_boundaries(self):
        self.path.write_text("WIFI_SSID=" + "ü"*16 + "\nWIFI_PASSWORD=" + "x"*63)
        self.assertEqual(list(map(len,self.values())), [32,63])
        for bad in ["WIFI_SSID="+"ü"*17, "WIFI_SSID=a\nWIFI_PASSWORD=kurz",
                    "WIFI_PASSWORD=12345678", "WIFI_SSID=a\nWIFI_PASSWORD="+"x"*64,
                    "WIFI_SSID=a\nWIFI_SSID=b", "WIFI_SSID='a", "WIFI_SSID=a\x00b"]:
            self.path.write_text(bad)
            with self.assertRaises(ValueError):
                self.values()


if __name__ == "__main__":
    unittest.main()
