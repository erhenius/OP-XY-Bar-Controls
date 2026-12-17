"""Run BAR gestures through the pinned SDK key queue and actual Bar Controls adapter."""
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


def check_release(sdk, cxx):
    root = Path(__file__).resolve().parents[1]
    platform = sdk / 'sdk/platform/opxy-1.2.1'
    sys.path.insert(0, str(sdk))
    from tooling.extensions import extension_at, generate_collection, generate_extension

    with TemporaryDirectory() as tmp:
        work = Path(tmp)
        # Match the SDK's extension_stock host fixture. Only the device boundary
        # gets doubles. Keep queue ordering, generated subscribers and BAR code.
        stock = (platform / 'stock.hpp').read_text()
        stock = stock.replace('typedef __UINTPTR_TYPE__ Address;',
                              'typedef __UINTPTR_TYPE__ Address;\nAddress host_stock_address(Address);')
        for pointer in ('T*', 'const volatile u32*', 'const volatile unsigned char*'):
            stock = stock.replace('reinterpret_cast<' + pointer + '>(address)',
                                  'reinterpret_cast<' + pointer + '>(host_stock_address(address))')
        (work / 'stock.hpp').write_text(stock)
        shutil.copyfile(platform / 'bar_controls.cpp', work / 'bar_controls.cpp')
        (work / 'extension_stock.cpp').write_text(
            (platform / 'extension_stock.cpp').read_text()
            .replace('#include "../extension_runtime.hpp"', '#include <extension_runtime.hpp>')
            .replace('#include "../extension_controls.hpp"', '#include <extension_controls.hpp>'))
        ext = extension_at(root / 'extension/bar_controls')
        generate_extension(work, ext)
        generate_collection(work, [ext], input_features=False)
        exe = work / 'bar-test'
        subprocess.run([cxx, '-std=c++11', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-DOPXY_PLAIN_EXTENSIONS', '-I', str(work), '-I', str(sdk / 'sdk/include'),
                        '-I', str(sdk / 'sdk/platform'), '-I', str(platform),
                        str(root / 'tests/bar_release.cpp'), '-o', str(exe)], check=True)
        subprocess.run([exe], check=True)


if __name__ == '__main__':
    check_release(Path(sys.argv[1]).resolve(), 'c++')
