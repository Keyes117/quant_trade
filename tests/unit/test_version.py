import unittest

from quant_trade import __version__


class VersionTests(unittest.TestCase):
    def test_version_is_semver_prefix(self) -> None:
        self.assertTrue(__version__.startswith("0."))


if __name__ == "__main__":
    unittest.main()
