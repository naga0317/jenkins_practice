
pipeline {
    agent any

    options {
        timestamps()
        timeout(time: 10, unit: 'MINUTES')
    }

    environment {
        REPO_URL = 'https://github.com/naga0317/jenkins_practice.git'
        APP_PORT = '9096'
        APP_NAME = 'main'
        PID_FILE = 'main.pid'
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

                    if ! command -v fuser >/dev/null 2>&1; then
                        echo "fuser is not installed"
                        exit 1
                    fi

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
                        main.c -o main -pthread

                    echo "Build successful"

                    ls -lh main
                '''
            }
        }

        // 4. Start application
        stage('Start Application') {
            steps {
                echo "Starting TCP server on port ${APP_PORT}"

                sh '''
                    set -eu

                    echo "Checking port $APP_PORT..."

                    # Identify processes using the port
                    PIDS=$(sudo /usr/bin/fuser \
                        -n tcp "$APP_PORT" 2>/dev/null || true)

                    if [ -n "$PIDS" ]; then

                        echo "Port $APP_PORT is occupied"
                        echo "Existing PIDs: $PIDS"

                        # Terminate existing listeners
                        sudo /usr/bin/fuser \
                            -k -TERM -n tcp "$APP_PORT" || true

                        # Wait for termination
                        for i in $(seq 1 10); do
                            if ! sudo /usr/bin/fuser \
                                -n tcp "$APP_PORT" >/dev/null 2>&1; then
                                break
                            fi
                            sleep 1
                        done

                        # Force termination if necessary
                        if sudo /usr/bin/fuser \
                            -n tcp "$APP_PORT" >/dev/null 2>&1; then

                            echo "Sending SIGKILL"

                            sudo /usr/bin/fuser \
                                -k -KILL -n tcp "$APP_PORT"
                        fi
                    else
                        echo "Port $APP_PORT is available"
                    fi

                    # Verify port is free
                    if sudo /usr/bin/fuser \
                        -n tcp "$APP_PORT" >/dev/null 2>&1; then

                        echo "ERROR: Port is still occupied"
                        exit 1
                    fi

                    echo "Port is free"

                    # Start application in background
                    ./"$APP_NAME" &

                    echo $! > "$PID_FILE"

                    PID=$(cat "$PID_FILE")

                    echo "Server PID: $PID"

                    # Wait until application is ready
                    for i in $(seq 1 15); do

                        if ! kill -0 "$PID" 2>/dev/null; then
                            echo "Server process exited unexpectedly"
                            exit 1
                        fi

                        if python3 -c "
import socket
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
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
                    set -eu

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

        # Send two integers
        s.sendall(f"{a} {b}".encode())

        response = b""

        # Receive response until Division line arrives
        while b"Division:" not in response:

            chunk = s.recv(1024)

            if not chunk:
                break

            response += chunk

        result = response.decode()

        print(result)

        # Validate expected results
        for value in expected:

            assert value in result, (
                f"Expected '{value}', got:\\n{result}"
            )

        print("TEST PASSED\\n")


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
                echo 'Checking application status'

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

                        echo "Stopping application PID: $PID"

                        kill -TERM "$PID" 2>/dev/null || true

                        # Wait for process termination
                        for i in $(seq 1 5); do

                            if ! kill -0 "$PID" 2>/dev/null; then
                                break
                            fi

                            sleep 1
                        done

                        # Force stop if still running
                        if kill -0 "$PID" 2>/dev/null; then
                            echo "Sending SIGKILL"
                            kill -KILL "$PID" 2>/dev/null || true
                        fi

                        echo "Application cleanup completed"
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

