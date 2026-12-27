import subprocess
import pytest

from test_utils import APPS, run_app

EXPECTED_OUTPUT = {
    "front": ["Running on host!\nFront app running!"],
    "rear": ["Running on host!\nRear app running!"],
}


@pytest.mark.parametrize("app_name", APPS)
def test_app_print(app_name):
    result = run_app(app_name, expected_code=0)
    for output in EXPECTED_OUTPUT[app_name]:
        assert output in result.stdout
