#!/bin/bash

# Script para carregar firmware no Raspberry Pi Pico W
# Uso: ./upload_firmware.sh

PROJECT_DIR="/home/hobson007breno/Downloads/codeReview/rp2040-freertos-template"
FIRMWARE_FILE="$PROJECT_DIR/build/src/rp2040-freertos-template.uf2"

echo "🚀 Carregando firmware no Raspberry Pi Pico W..."

# Verificar se o arquivo .uf2 existe
if [ ! -f "$FIRMWARE_FILE" ]; then
    echo "❌ Erro: Arquivo de firmware não encontrado: $FIRMWARE_FILE"
    echo "💡 Execute 'make' no diretório build/ para compilar o projeto primeiro."
    exit 1
fi

# Mostrar informações do arquivo
echo "📁 Arquivo: $(basename $FIRMWARE_FILE)"
echo "📊 Tamanho: $(du -h $FIRMWARE_FILE | cut -f1)"

# Tentar detectar dispositivo Pico
echo "🔍 Verificando dispositivos conectados..."
picotool info -a 2>/dev/null

# Verificar se está em modo BOOTSEL
if picotool info >/dev/null 2>&1; then
    echo "✅ Pico detectado em modo BOOTSEL"
else
    echo "⚠️  Pico não está em modo BOOTSEL"
    echo "🔄 Tentando forçar entrada em modo BOOTSEL..."
    
    # Tentar forçar BOOTSEL se dispositivo estiver rodando firmware
    if picotool reboot -f -u 2>/dev/null; then
        echo "🔄 Aguardando dispositivo entrar em modo BOOTSEL..."
        sleep 3
    else
        echo "⚠️  Não foi possível forçar BOOTSEL automaticamente"
        echo "🔧 Faça manualmente:"
        echo "   1. Segure o botão BOOTSEL no Pico"
        echo "   2. Conecte o cabo USB (mantendo BOOTSEL pressionado)"
        echo "   3. Solte o BOOTSEL"
        echo "   4. Execute novamente este script"
        exit 1
    fi
fi

# Carregar firmware
echo "📤 Carregando firmware..."
if picotool load "$FIRMWARE_FILE" -x; then
    echo "🎉 Firmware carregado com sucesso!"
    echo "🔄 Dispositivo reiniciado automaticamente"
    echo ""
    echo "✅ Status: Sistema FreeRTOS está rodando"
    echo "🔌 Para monitorar: screen /dev/ttyACM0 115200"
else
    echo "❌ Erro ao carregar firmware"
    exit 1
fi

echo "✨ Processo concluído!"