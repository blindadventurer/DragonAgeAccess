import frida, sys, time
dev = frida.get_device_manager().add_remote_device('127.0.0.1:27052')
s = dev.attach('Gadget')
code = open(sys.argv[1], encoding='utf-8').read() if len(sys.argv) > 1 else "send(Process.arch+' '+Process.id+' '+Process.getModuleByName('DAOrigins.exe').base)"
sc = s.create_script(code)
sc.on('message', lambda m, d: print(m.get('payload', m), flush=True))
sc.load()
time.sleep(float(sys.argv[2]) if len(sys.argv) > 2 else 1)
s.detach()
