"""Regression check for the primary detection, not a dataset accuracy metric."""
import subprocess

def run(name,backend):
    result=subprocess.check_output(['build/detect','decode',f'input/{name}.jpg',
                                    f'build/{name}.{backend}',f'build/{name}-{backend}.ppm'],text=True)
    lines=result.splitlines()
    if not lines or lines[0].split()[0]!=name:
        raise ValueError((name,backend,lines))
    print(name, backend, len(lines), 'boxes:', *lines)
    return list(map(float,lines[0].split()[1:]))

for name in ['bear','zebra','giraffe']:
    a,b=run(name,'ort'),run(name,'sim')
    if abs(a[0]-b[0])>0.05 or max(abs(x-y) for x,y in zip(a[1:],b[1:]))>3:
        raise ValueError(f'{name}: primary detection drift')
