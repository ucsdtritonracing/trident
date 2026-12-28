from contextlib import contextmanager

import pytest
import zmq
from test_utils import APPS, run_app

CLI11_VALIDATION_ERROR_CODE = 105
CAN_SEND_PORTS = [8053, 8054]


@contextmanager
def occupy_port(port: int):
    """Occupy a port to see if it conflicts with the application."""
    with zmq.Context() as ctx, ctx.socket(zmq.PUB) as sock:
        sock.bind(f"tcp://localhost:{port}")
        yield


@pytest.mark.parametrize("app_name", APPS)
@pytest.mark.parametrize("base_port", CAN_SEND_PORTS)
def test_port_offset_send_ports(app_name, base_port):
    with occupy_port(base_port):
        run_app(app_name, expected_code=1)
        run_app(app_name, "--port-offset", "100")
    with occupy_port(base_port + 100):
        run_app(app_name)
        run_app(app_name, "--port-offset", "100", expected_code=1)


@pytest.mark.parametrize("app_name", APPS)
def test_no_port_offset(app_name):
    result = run_app(app_name)
    assert "Host port offset: 0" in result.stdout


@pytest.mark.parametrize("app_name", APPS)
def test_port_offset_zero(app_name):
    result = run_app(app_name, "--port-offset", "0")
    assert "Host port offset: 0" in result.stdout


@pytest.mark.parametrize("app_name", APPS)
def test_port_offset_100(app_name):
    result = run_app(app_name, "--port-offset", "100")
    assert "Host port offset: 100" in result.stdout


@pytest.mark.parametrize("app_name", APPS)
@pytest.mark.parametrize("offset", ["-1", "2000", "abcd"])
def test_port_offset_invalid(app_name, offset):
    run_app(app_name, "--port-offset", offset, expected_code=CLI11_VALIDATION_ERROR_CODE)
