import socket
import json
import os

SOCKET_PATH = "/tmp/mechro.sock"

def test_agent(keyword):
    if not os.path.exists(SOCKET_PATH):
        print("Error: C-Agent socket not found. Is the agent running?")
        return

    client = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    try:
        client.connect(SOCKET_PATH)
        client.sendall(keyword.encode())
        response = client.recv(1024).decode()
        print(f"Input: {keyword} -> Response: {json.loads(response)}")
    finally:
        client.close()

if __name__ == "__main__":
    test_agent("The pressure is dropping")
    test_agent("Heater plate is cold")