import os
import sys

def analyze_rda(filepath):
    if not os.path.exists(filepath):
        print(f"Ошибка: файл не найден: {filepath}")
        return

    size = os.path.getsize(filepath)
    print(f"Файл: {os.path.basename(filepath)}")
    print(f"Размер: {size} байт ({size / 1024:.2f} КБ)")
    
    # Читаем первые 128 байт
    with open(filepath, 'rb') as f:
        header = f.read(128)
    
    # Выводим hex-дамп (по 16 байт в строке)
    print("\nПервые 128 байт (HEX):")
    print("-" * 50)
    for i in range(0, len(header), 16):
        chunk = header[i:i+16]
        # Формируем hex-строку
        hex_part = ' '.join(f'{b:02x}' for b in chunk)
        # Дополняем до 16 байт для выравнивания, если конец файла
        hex_part = hex_part.ljust(47) 
        # ASCII часть (читаемые символы, остальное точки)
        ascii_part = ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk)
        print(f"{hex_part}  |  {ascii_part}")
    print("-" * 50)

if __name__ == "__main__":
    # Если путь не передан, ищем rda в текущей папке
    rda_file = None
    for file in os.listdir('.'):
        if file.lower().endswith('.rda'):
            rda_file = file
            break
    
    if len(sys.argv) > 1:
        rda_file = sys.argv[1]
    
    if rda_file:
        analyze_rda(rda_file)
    else:
        print("Не найдено .rda файлов в текущей директории. Положите game.rda сюда или укажите путь как аргумент.")
