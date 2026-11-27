#!/usr/bin/env python3
"""Run the platform-independent Kotlin routing regression with the cached compiler."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
gradle_lib=next((root/'.build-tools/gradle-cache/wrapper/dists').glob('gradle-*/**/lib/kotlin-compiler-embeddable-*.jar')).parent
classpath=':'.join(str(p) for p in gradle_lib.glob('*.jar'))
out=Path('/tmp/azibox-network-policy-test');out.mkdir(exist_ok=True)
subprocess.run(['java','-cp',classpath,'org.jetbrains.kotlin.cli.jvm.K2JVMCompiler','-no-stdlib','-no-reflect','-classpath',classpath,str(root/'mobile/native/android/NetworkRoutePolicy.kt'),str(root/'tests/NetworkRoutePolicyTest.kt'),'-d',str(out)],check=True)
result=subprocess.run(['java','-cp',str(out)+':'+classpath,'ru.azibox.controller.NetworkRoutePolicyTestKt'])
raise SystemExit(result.returncode)
