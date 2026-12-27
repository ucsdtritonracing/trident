import pytest

from test_utils import APPS, run_app

CLI11_VALIDATION_ERROR_CODE = 105


@pytest.mark.parametrize("app_name", APPS)
def test_no_port_offset(app_name):
    EXPECTED_OUTPUT = "Host port offset: 0"
    result = run_app(app_name)
    assert EXPECTED_OUTPUT in result.stdout

@pytest.mark.parametrize("app_name", APPS)
def test_port_offset_zero(app_name):
    EXPECTED_OUTPUT = "Host port offset: 0"
    result = run_app(app_name, "--port-offset", "0")
    assert EXPECTED_OUTPUT in result.stdout

@pytest.mark.parametrize("app_name", APPS)
def test_port_offset_100(app_name):
    EXPECTED_OUTPUT = "Host port offset: 100"
    result = run_app(app_name, "--port-offset", "100")
    assert EXPECTED_OUTPUT in result.stdout

@pytest.mark.parametrize("app_name", APPS)
@pytest.mark.parametrize("offset", ["-1", "2000", "abcd"])
def test_port_offset_invalid(app_name, offset):
    run_app(app_name, "--port-offset", offset, expected_code=CLI11_VALIDATION_ERROR_CODE)
