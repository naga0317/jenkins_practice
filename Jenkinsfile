
pipeline {
    agent any

    options {
        timestamps()
        timeout(time: 10, unit: 'MINUTES')
    }

    environment {
        REPO_URL = 'https://github.com/naga0317/jenkins_practice.git'
        APP_PORT = '9096'
        APP_NAME = 'server'
        PID_FILE = 'server.pid'
    }

    stages {

        // 1. Checkout source code
        stage('Checkout Code') {
            steps {
                echo 'Checking out code from GitHub'

                git branch: 'main',
                    url: "${REPO_URL}"

                sh '''
                    echo "Repository contents:"
                    ls -la
                '''
            }
        }

        // 2. Check dependencies
        stage('Check Dependencies') {
            steps {
                echo 'Checking dependencies'

                sh '''
                    set -eu

                    gcc --version
                    python3 --version

                    test -f main.c

                    echo "Dependencies checked successfully"
                '''
            }
        }

        // 3. Build application
        stage('Build Application') {
            steps {
                echo 'Building multi-threaded TCP server'

                sh '''
                    set -eu

                    gcc -Wall -Wextra -Werror -g \
                        main.c -o server -pthread

                    echo "Build successful"

                    ls -lh server
                '''
            }
        }

        // 4. Start application
        stage('Start Application') {
            steps {
                echo "Starting server on port ${APP_PORT}"

                sh '''
                    set -eu

                    echo "Checking port $APP_PORT..."

                    python3 - <<'PY'
import socket
import sys

port = 9096

s = socket.socket()
s.settimeout(1)
result = s.connect_ex(("127.0.0.1", port))
s.close()

if result == 0:
    print(f"ERROR: Port {port} is already in use")
    sys.exit(1)

print(f"Port {port} is available")
PY

                    # Start application in background
                    ./server &

                    echo $! > "$PID_FILE"

                    echo "Server PID: $(cat "$PID_FILE")"

                    # Wait for server startup
                    for i in $(seq 1 15); do

                        PID=$(cat "$PID_FILE")

                        if ! kill -0 "$PID" 2>/dev/null; then
                            echo "Server process exited unexpectedly"
                            exit 1
                        fi

                        if python3 -c "
import socket
s = socket.socket()
s.settimeout(1)
result = s.connect_ex(('127.0.0.1', 9096))
s.close()
raise SystemExit(0 if result == 0 else 1)
"; then
                            echo "TCP server started successfully"
                            exit 0
                        fi

                        sleep 1
                    done

                    echo "Server startup timeout"
                    exit 1
                '''
            }
        }

        // 5. Integration tests
        stage('Integration Test') {
            steps {
                echo 'Testing arithmetic operations'

                sh '''
                    python3 - <<'PY'
import socket

HOST = "127.0.0.1"
PORT = 9096

def test_calculator(a, b, expected):

    print(f"Testing input: {a} {b}")

    with socket.create_connection(
        (HOST, PORT), timeout=5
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
                f"Expected '{value}', got:\n{result}"
            )

        print("TEST PASSED\n")


# Test 1: Normal arithmetic
test_calculator(20, 10, [
    "Addition: 30",
    "Subtraction: 10",
    "Multiplication: 200",
    "Division: 2.00"
])

# Test 2: Larger integers
test_calculator(100, 25, [
    "Addition: 125",
    "Subtraction: 75",
    "Multiplication: 2500",
    "Division: 4.00"
])

# Test 3: Division by zero
test_calculator(10, 0, [
    "Addition: 10",
    "Subtraction: 10",
    "Multiplication: 0",
    "Undefined (division by zero)"
])

# Test 4: Negative integers
test_calculator(-20, 5, [
    "Addition: -15",
    "Subtraction: -25",
    "Multiplication: -100",
    "Division: -4.00"
])

print("ALL INTEGRATION TESTS PASSED")
PY
                '''
            }
        }

        // 6. Application status
        stage('Application Status') {
            steps {
                echo 'Verifying application process'

                sh '''
                    set -eu

                    PID=$(cat "$PID_FILE")

                    if kill -0 "$PID" 2>/dev/null; then
                        echo "Application is running"
                        echo "PID: $PID"
                        echo "Port: $APP_PORT"
                    else
                        echo "Application is not running"
                        exit 1
                    fi
                '''
            }
        }
    }

    // 7. Cleanup
    post {
        always {
            echo 'Stopping TCP server'

            sh '''
                if [ -f "$PID_FILE" ]; then

                    PID=$(cat "$PID_FILE")

                    if kill -0 "$PID" 2>/dev/null; then

                        kill "$PID"

                        # Wait for graceful shutdown
                        for i in $(seq 1 5); do

                            if ! kill -0 "$PID" 2>/dev/null; then
                                break
                            fi

                            sleep 1
                        done

                        # Force stop if required
                        if kill -0 "$PID" 2>/dev/null; then
                            kill -9 "$PID" 2>/dev/null || true
                        fi

                        echo "Application stopped"
                    fi

                    rm -f "$PID_FILE"
                fi
            '''
        }

        success {
            echo 'BUILD SUCCESSFUL: Application built and tested'
        }

        failure {
            echo 'BUILD FAILED: Check Jenkins console output'
        }
    }
}

