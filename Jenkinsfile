
pipeline {
    agent any

    options {
        timestamps()
        timeout(time: 10, unit: 'MINUTES')
    }

    environment {
        REPO_URL = 'https://github.com/naga0317/jenkins_practice.git'
        APP_PORT = '8080'
        APP_NAME = ''
        APP_LOG = '.log'
        PID_FILE = '.pid'
    }

    stages {

        stage('Checkout Code') {
            steps {
                echo 'Checking out C TCP  from GitHub'

                git branch: 'main',
                    url: "${REPO_URL}"

                sh '''
                    echo "Repository contents:"
                    ls -la
                '''
            }
        }

        stage('Check Dependencies') {
            steps {
                sh '''
                    set -eu

                    echo "Checking GCC..."
                    gcc --version

                    echo "Checking Python..."
                    python3 --version

                    echo "Checking source file..."
                    test -f .c
                '''
            }
        }

        stage('Build Application') {
            steps {
                echo 'Compiling multi-threaded TCP '

                sh '''
                    set -eu

                    gcc -Wall -Wextra -Werror -g \
                        .c \
                        -o  \
                        -pthread

                    echo "Build successful"

                    ls -lh 
                '''
            }
        }

        stage('Start Application') {
            steps {
                echo 'Starting TCP  on the Jenkins machine'

                sh '''
                    set -eu

                    # Check whether port 8080 is already occupied
                    if python3 -c "
import socket
s = socket.socket()
s.settimeout(1)
result = s.connect_ex(('127.0.0.1', 9090))
s.close()
raise SystemExit(0 if result == 0 else 1)
"; then
                        echo "Port 9090 is already occupied"
                        exit 1
                    fi

                    # Start application in background
                    nohup ./$APP_NAME \
                        > "$APP_LOG" 2>&1 \
                        < /dev/null &

                    echo $! > "$PID_FILE"

                    echo "Server PID: $(cat "$PID_FILE")"

                    # Wait until  starts listening
                    for i in $(seq 1 15); do
                        if python3 -c "
import socket
s = socket.socket()
s.settimeout(1)
result = s.connect_ex(('127.0.0.1', 9090))
s.close()
raise SystemExit(0 if result == 0 else 1)
"; then
                            echo "TCP  is listening on port 8080"
                            exit 0
                        fi

                        sleep 1
                    done

                    echo "Server failed to start"
                    cat "$APP_LOG"
                    exit 1
                '''
            }
        }

        stage('Integration Test') {
            steps {
                echo 'Testing TCP arithmetic operations'

                sh '''
                    set -eu

                    python3 - <<'PY'
import socket

HOST = "127.0.0.1"
PORT = 9090

def test_calculator(a, b, expected):
    with socket.create_connection((HOST, PORT), timeout=5) as s:
        s.settimeout(5)

        # Send one request per TCP connection
        s.sendall(f"{a} {b}".encode())

        response = b""

        while b"Division:" not in response:
            chunk = s.recv(1024)
            if not chunk:
                break
            response += chunk

        result = response.decode()

        print(f"Input: {a} {b}")
        print(result)

        for value in expected:
            assert value in result, (
                f"Expected {value}, got: {result}"
            )

        print("TEST PASSED\\n")


test_calculator(
    20, 10,
    [
        "Addition: 30",
        "Subtraction: 10",
        "Multiplication: 200",
        "Division: 2.00"
    ]
)

test_calculator(
    100, 25,
    [
        "Addition: 125",
        "Subtraction: 75",
        "Multiplication: 2500",
        "Division: 4.00"
    ]
)

test_calculator(
    10, 0,
    [
        "Addition: 10",
        "Subtraction: 10",
        "Multiplication: 0",
        "Undefined (division by zero)"
    ]
)

print("ALL INTEGRATION TESTS PASSED")
PY
                '''
            }
        }

        stage('Application Status') {
            steps {
                sh '''
                    set -eu

                    echo "Checking  process..."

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

    post {
        always {
            echo 'Cleaning up application'

            sh '''
                if [ -f "$PID_FILE" ]; then
                    PID=$(cat "$PID_FILE")

                    if kill -0 "$PID" 2>/dev/null; then
                        kill "$PID"

                        # Wait for graceful process exit
                        for i in $(seq 1 5); do
                            if ! kill -0 "$PID" 2>/dev/null; then
                                break
                            fi
                            sleep 1
                        done

                        # Force stop if still running
                        if kill -0 "$PID" 2>/dev/null; then
                            kill -9 "$PID" 2>/dev/null || true
                        fi

                        echo "Server stopped"
                    fi

                    rm -f "$PID_FILE"
                fi
            '''

            archiveArtifacts artifacts: '.log',
                             allowEmptyArchive: true
        }

        success {
            echo 'BUILD SUCCESSFUL: TCP  built and tested.'
        }

        failure {
            echo 'BUILD FAILED: Check Jenkins console output.'
        }
    }
}

