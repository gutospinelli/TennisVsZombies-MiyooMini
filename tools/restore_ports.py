#!/usr/bin/env python3
"""
Restores all *.notfound files back to *.port and clears shortcut caches in OnionOS Ports.
"""

import os
import sys

def restore_ports(target_dir):
    if not os.path.exists(target_dir):
        print(f"Erro: Diretório não encontrado: {target_dir}")
        return

    count = 0
    cache_count = 0

    print(f"Varrendo diretório: {target_dir}\n")

    for root, dirs, files in os.walk(target_dir):
        for f in files:
            # 1. Rename *.notfound -> *.port
            if f.endswith(".notfound"):
                old_path = os.path.join(root, f)
                new_name = f[:-9] + ".port" # replace .notfound with .port
                new_path = os.path.join(root, new_name)
                os.rename(old_path, new_path)
                print(f"  [RESTAURADO] {f} -> {new_name}")
                count += 1
            
            # 2. Remove Shortcuts_cache*.db
            elif f.startswith("Shortcuts_cache") and f.endswith(".db"):
                cache_path = os.path.join(root, f)
                try:
                    os.remove(cache_path)
                    print(f"  [CACHE LIMPO] {f}")
                    cache_count += 1
                except Exception as e:
                    print(f"  [ERRO] Não foi possível apagar {f}: {e}")

    print(f"\n==========================================")
    print(f"Concluído com sucesso!")
    print(f"Total de jogos restaurados: {count}")
    print(f"Total de caches limpos: {cache_count}")
    print(f"==========================================")

def main():
    if len(sys.argv) > 1:
        target = sys.argv[1]
    else:
        # Check standard volume paths on Mac
        volumes = "/Volumes"
        found = []
        if os.path.exists(volumes):
            for v in os.listdir(volumes):
                p = os.path.join(volumes, v, "Roms", "PORTS")
                if os.path.exists(p):
                    found.append(p)

        if len(found) == 1:
            target = found[0]
            print(f"Cartão SD do Miyoo Mini detectado automaticamente em: {target}\n")
        else:
            print("Uso: python3 restore_ports.py <caminho_da_pasta_PORTS>")
            print("Exemplo: python3 restore_ports.py '/Volumes/MIYOO/Roms/PORTS'")
            return

    restore_ports(target)

if __name__ == "__main__":
    main()
