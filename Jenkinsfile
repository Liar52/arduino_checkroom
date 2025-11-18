pipeline {
    agent any

    environment {
        SKIP_BUILD = "false"
        ENVIRONMENT = "development"
        PROJECT_PATH = "."
    }

    stages {
        stage('Checkout') {
            steps {
                checkout scm
            }
        }

        stage('Debug Environment') {
            steps {
                sh '''
                    echo "Ruta actual del Workspace:"
                    pwd
                    echo "Archivos disponibles:"
                    ls -la
                    echo "Compilador C++ versión:"
                    g++ --version || echo "No hay g++ instalado"
                '''
            }
        }

        stage('Build Arduino (Opcional)') {
            when {
                expression { return !env.SKIP_BUILD?.toBoolean() }
            }
            steps {
                echo "Aquí puedes compilar tu código Arduino usando Arduino CLI o instalar dependencias."
                sh '''
                    echo "[INFO] Simulación de build para archivos Arduino..."
                    # arduino-cli compile --fqbn arduino:avr:uno ./ --output-dir ./build
                '''
            }
        }

        stage('Deploy (Opcional)') {
            when {
                expression { return env.ENVIRONMENT == 'production' }
            }
            steps {
                echo '[DEPLOY] Podrías automatizar despliegues de firmware o binarios embebidos aquí.'
            }
        }
    }

    post {
        success {
            echo '✅ El pipeline Arduino se completó exitosamente.'
        }
        failure {
            echo '❌ Hubo un error en el pipeline.'
        }
    }
}
