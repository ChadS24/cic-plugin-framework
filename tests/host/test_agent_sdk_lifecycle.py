"""Linux lifecycle proof with public-ABI fake graphics; no private CFW sources.
Run with CFW_TEST_SDK pointing at an exported SDK containing lib/linux.
"""
import os
from pathlib import Path
import shutil
import signal
import socket
import struct
import subprocess
import tempfile
import time
import unittest

ROOT = Path(__file__).resolve().parents[2]
SDK = Path(os.environ.get('CFW_TEST_SDK', str(ROOT/'out/sdk')))

FAKE_GFX = r'''
#include <cicfw/gfx.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
static void record(char c) { FILE *f=fopen(getenv("CFW_GFX_TEST_LOG"),"a"); if(f){fprintf(f,"%c %ld\n",c,(long)getpid());fclose(f);} }
static int open_gfx(void **p,int *w,int *h){if(getenv("CFW_GFX_TEST_OPEN_FAIL")){record('F');return -1;}*p=(void*)1;*w=800;*h=480;record('O');return 0;}
static int present(void *p,const unsigned char *b,unsigned s){static int once;(void)p;(void)b;(void)s;if(!once++){record('P');}return 0;}
static int close_gfx(void *p){(void)p;record('C');return 0;}
static int restore(void){record('R');return 0;}
static const CicFwGfxV1 gfx={1,sizeof(CicFwGfxV1),open_gfx,present,close_gfx,restore};
const CicFwGfxV1 *cicfw_gfx_query(void){return &gfx;}
'''
HARNESS = r'''
#include <cicfw/module.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
extern const CicFwModuleV1 *cicfw_module_query(void);
static unsigned leaves;
static void empty(void *p){(void)p;}
static void leave(void *p){(void)p;++leaves;}
int main(int argc,char **argv){
  CicFwHostV1 h; const CicFwModuleV1 *m=cicfw_module_query(); void *s=0,*next=0; CicFwKeyEventV1 k={sizeof k,CICFW_KEY_CW,1,1}; clock_t start;
  if(argc!=2)return 2;
  memset(&h,0,sizeof h);h.abi_major=1;h.struct_size=sizeof h;h.capabilities=3;h.dir=argv[1];h.enter_fullscreen=empty;h.request_leave_fullscreen=leave;
  if(m->init(&h,&s))return 3;
  m->select(s,0);
  /* Input is queued before renderer READY, including pressure and BACK. */
  {int i;for(i=0;i<256;++i)m->event(s,CICFW_MOD_EV_KEY,k.key,&k);}
  m->event(s,CICFW_MOD_EV_VISIBILITY,0,0);
  usleep(700000);
  m->event(s,CICFW_MOD_EV_VISIBILITY,1,0);usleep(250000);
  m->event(s,CICFW_MOD_EV_VISIBILITY,0,0);usleep(250000);
  m->event(s,CICFW_MOD_EV_VISIBILITY,1,0);usleep(250000);
  m->event(s,CICFW_MOD_EV_VISIBILITY,0,0);m->event(s,CICFW_MOD_EV_VISIBILITY,1,0);usleep(250000);
  start=clock();m->shutdown(s);
  if((double)(clock()-start)/CLOCKS_PER_SEC>.1)return 4;
  /* Re-init before previous worker reaps cannot reuse freed/current state. */
  if(m->init(&h,&next))return 5;
  m->shutdown(next);usleep(800000);
  return 0;
}
'''

@unittest.skipUnless(os.name=='posix' and shutil.which('gcc') and (SDK/'lib/linux/libcicfw-ui.so.1').is_file(), 'requires Linux GCC and exported Linux UI/LVGL SDK (CFW_TEST_SDK)')
class AgentSdkLifecycleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp=tempfile.TemporaryDirectory(prefix='cfw lifecycle ');cls.base=Path(cls.temp.name)
        cls.lib=SDK/'lib/linux'; cls.template=ROOT/'sdk/templates/graphical'
        cls.env=os.environ.copy();cls.env['LD_LIBRARY_PATH']=str(cls.base)+':'+str(cls.lib)
        cls.flags=['gcc','-std=gnu99','-Wall','-Wextra','-Werror','-I'+str(SDK/'include'),'-I'+str(cls.template),'-DLV_CONF_INCLUDE_SIMPLE']
        (cls.base/'gfx.c').write_text(FAKE_GFX)
        cls.compile(['-fPIC','-shared',cls.base/'gfx.c','-Wl,-soname,libcicfw-gfx.so','-o',cls.base/'libcicfw-gfx.so'])
        cls.compile([cls.template/'renderer.c',cls.template/'app.c',cls.lib/'libcicfw-ui.so.1',cls.lib/'libcicfw-lvgl8.so.1',cls.base/'libcicfw-gfx.so','-lm','-o',cls.base/'renderer'])
        cls.compile([cls.template/'recovery.c',cls.base/'libcicfw-gfx.so','-o',cls.base/'recovery'])
        (cls.base/'harness.c').write_text(HARNESS)
        cls.compile([cls.template/'adapter.c',cls.base/'harness.c','-pthread','-o',cls.base/'harness'])
    @classmethod
    def compile(cls,args):
        subprocess.run([str(x) for x in cls.flags+args],check=True,capture_output=True,text=True)
    @classmethod
    def tearDownClass(cls):cls.temp.cleanup()
    def setUp(self):
        self.env=dict(type(self).env)
        self.log=self.base/(self._testMethodName+'.log');self.env['CFW_GFX_TEST_LOG']=str(self.log)
    def records(self):return self.log.read_text().splitlines() if self.log.exists() else []
    def wait_record(self,kind,timeout=4):
        end=time.monotonic()+timeout
        while time.monotonic()<end:
            if any(line.startswith(kind+' ') for line in self.records()):return
            time.sleep(.025)
        self.fail('missing '+kind+': '+repr(self.records()))
    def renderer(self):
        a,b=socket.socketpair(socket.AF_UNIX,socket.SOCK_DGRAM);a.settimeout(4)
        p=subprocess.Popen([str(self.base/'renderer'),str(b.fileno()),str(os.getpid()),str(self.base)],pass_fds=(b.fileno(),),env=self.env)
        b.close();self.addCleanup(a.close)
        self.addCleanup(lambda: p.poll() is None and (p.kill(),p.wait()))
        self.assertEqual(struct.unpack('6I',a.recv(24))[0],5)
        return p,a
    def test_focus_hide_show_and_renderer_death(self):
        p,s=self.renderer()
        s.send(struct.pack('6I',2,1,0,0,0,0));self.wait_record('P')
        s.send(struct.pack('6I',2,0,0,0,0,0));time.sleep(.15)
        self.assertGreaterEqual(sum(x.startswith('C ') for x in self.records()),1)
        s.send(struct.pack('6I',2,1,0,0,0,0));time.sleep(.15)
        p.kill();p.wait();self.wait_record('R')
        self.assertGreaterEqual(sum(x.startswith('O ') for x in self.records()),2)
    def test_adapter_startup_pressure_shutdown_reinitialization(self):
        subprocess.run([str(self.base/'harness'),str(self.base)],env=self.env,check=True,timeout=8)
        self.wait_record('C');self.assertTrue(any(x.startswith('P ') for x in self.records()))
        self.assertGreaterEqual(sum(x.startswith('O ') for x in self.records()),3)
    def test_failed_open_preserves_independent_recovery(self):
        self.env['CFW_GFX_TEST_OPEN_FAIL']='1'
        p,s=self.renderer()
        s.send(struct.pack('6I',2,1,0,0,0,0))
        self.wait_record('F')
        self.assertNotEqual(p.wait(timeout=4),0)
        self.wait_record('R')
    def test_recovery_has_no_ui_lvgl_dependency(self):
        info=subprocess.run(['ldd',str(self.base/'recovery')],env=self.env,capture_output=True,text=True,check=True).stdout
        self.assertNotIn('lvgl',info);self.assertNotIn('cicfw-ui',info)
        r,w=os.pipe()
        try:
            p=subprocess.Popen([str(self.base/'recovery'),'2147483647',str(w)],pass_fds=(w,),env=self.env)
            os.close(w);w=-1
            self.assertEqual(os.read(r,1),b'R');self.assertEqual(p.wait(timeout=3),0);self.wait_record('R')
        finally:
            os.close(r)
            if w>=0:os.close(w)
    def test_parent_death_closes_overlay(self):
        script='''import os,socket,subprocess,time
s,t=socket.socketpair(socket.AF_UNIX,socket.SOCK_DGRAM)
p=subprocess.Popen([os.environ['CFW_RENDERER'],str(t.fileno()),str(os.getpid()),os.environ['CFW_PROJECT']],pass_fds=(t.fileno(),))
t.close();s.recv(24)
import struct
s.send(struct.pack('6I',2,1,0,0,0,0));time.sleep(.2)
os._exit(0)
'''
        env=dict(self.env,CFW_RENDERER=str(self.base/'renderer'),CFW_PROJECT=str(self.base))
        subprocess.run(['python3','-c',script],env=env,check=True,timeout=5)
        self.wait_record('C');self.assertTrue(any(x.startswith('P ') for x in self.records()))

if __name__=='__main__':unittest.main()
