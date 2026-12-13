
pipeline {
    agent any

    options {
        timestamps()
        timeout(time: 10, unit: 'MINUTES')
    }

    environment {
        REPO_URL = 'https://github.com/naga0317/jenkins_practice.git'
        APP_PORT = '9095'
    }

    stages {

        stage('Checkout Code') {
            steps {
                git branch: 'main',
                    url: "${REPO_URL}"

                sh 'ls -la'
            }
        }

        stage('Check Dependencies') {
            steps {
                sh '''
                    gcc --version
                    python3 --version
                    test -f server.c
                '''
            }
        }

        stage('Build Application') {
            steps {
                sh '''
                    gcc -Wall -Wextra -Werror -g \
                        server.c -o server -pthread

                    echo "Build successful"
                '''
            }
        }

        stage('Start Application') {
            steps {
                sh '''
                    set -eu

                    # Check port availability
                    python3 -c "
import socket
s = socket.socket()
s.settimeout(1)
result = s.connect_ex(('127.0.0.1', 9095))
s.close()
raise SystemExit(1 if result == 0 else 0)
"

                    # Start application in background
                    ./server &

                    echo $! > server.pid

                    echo "Server PID: $(cat server.pid)"

                    # Wait until server starts
                    for i in $(seq 1 15); do
                        if python3 -c "
import socket
s = socket.socket()
s.settimeout(1)
result = s.connect_ex(('127.0.0.1', 9095))
s.close()
raise SystemExit(0 if result == 0 else 1)
"; then
                            echo "Server started successfully"
                            exit 0
                        fi

                        sleep 1
                    done

                    echo "Server startup failed"
                    exit 1
                '''
            }
        }

        stage('Integration Test') {
            steps {
                sh '''
                    python3 - <<'PY'
import socket

def test_calculator(a, b, expected):
    with socket.create_connection(
        ("127.0.0.1", 9095), timeout=5
    ) as s:

        s.settimeout(5)
        s.sendall(f"{a} {b}".encode())

        response = b""

        while b"Division:" not in response:
            chunk = s.recv(1024)

            if not chunk:
                break

            response += chunk

        result = response.decode()
        print(result)

        for value in expected:
            assert value in result, (
                f"Expected {value}, got {result}"
            )

        print("TEST PASSED\\n")


test_calculator(20, 10, [
    "Addition: 30",
    "Subtraction: 10",
    "Multiplication: 200",
    "Division: 2.00"
])

test_calculator(100, 25, [
    "Addition: 125",
    "Subtraction: 75",
    "Multiplication: 2500",
    "Division: 4.00"
])

test_calculator(10, 0, [
    "Addition: 10",
    "Subtraction: 10",
    "Multiplication: 0",
    "Undefined (division by zero)"
])

print("ALL TESTS PASSED")
PY
                '''
            }
        }

        stage('Application Status') {
            steps {
                sh '''
                    PID=$(cat server.pid)

                    if kill -0 "$PID" 2>/dev/null; then
                        echo "Application is running"
                        echo "PID: $PID"
                    else
                        echo "Application is not running"
                        exit 1
                    fi
                '''
            }
        }
    }

    post {
        always {
            echo 'Stopping application'

            sh '''
                if [ -f server.pid ]; then
                    PID=$(cat server.pid)

                    if kill -0 "$PID" 2>/dev/null; then
                        kill "$PID"

                        for i in $(seq 1 5); do
                            if ! kill -0 "$PID" 2>/dev/null; then
                                break
                            fi
                            sleep 1
                        done

                        if kill -0 "$PID" 2>/dev/null; then
                            kill -9 "$PID" 2>/dev/null || true
                        fi

                        echo "Application stopped"
                    fi

                    rm -f server.pid
                fi
            '''
        }

        success {
            echo 'BUILD SUCCESSFUL'
        }

        failure {
            echo 'BUILD FAILED'
        }
    }
}

