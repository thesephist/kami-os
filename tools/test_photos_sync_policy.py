"""Check Photos idle policy, cover/resume selection and exit cleanup."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];source=(root/'src/apps/photos_app.cpp').read_text()
def function(name):
 start=source.index(name);brace=source.index('{',start);depth=1;end=brace+1
 while depth:
  depth += (source[end]=='{')-(source[end]=='}');end+=1
 return source[start:end]
with tempfile.TemporaryDirectory() as temp:
 p=Path(temp)
 code=r'''
#include <cassert>
#include <cstring>
#include "core/health_policy.h"
#include "apps/photos_flow.h"
namespace flow = apps::photos::flow;
flow::Model s_m;
int s_thumbnailIndex=0,closed=0,cleared=0,saved=0;
bool s_loaderPainted=true,s_browsePending=false;
unsigned s_noticeUntil=100;
void saveCards(){++saved;}
struct Preview {void close(){}} s_preview;
char s_resumePath[272]={};
struct File {const char* path="/videos/fixture.avi";};
struct Library {File file;const File& operator[](int){return file;}void close(){++closed;}} s_library;
const File& current(){return s_library[s_m.index];}
struct Thumbnail {void clear(){++cleared;}} s_thumbnail;
size_t strlcpy(char* out,const char* in,size_t n){if(n){std::strncpy(out,in,n-1);out[n-1]=0;}return std::strlen(in);}
'''
 for name in ['static void closeGallery(bool save)', 'static void exitApp()', 'static void coverGallery()', 'static core::health::RuntimePolicy runtimePolicy()']:code+=function(name)+'\n'
 code+=r'''
int main(){
 flow::loaded(s_m,1);
 auto policy=runtimePolicy();assert(policy.allowIdleReturn&&!policy.reportActivity);
 s_browsePending=true;policy=runtimePolicy();assert(policy.allowIdleReturn&&policy.reportActivity);
 assert(policy.allowBackgroundUploads&&policy.allowPowerSleep);
 coverGallery();policy=runtimePolicy();assert(policy.allowIdleReturn&&!policy.reportActivity);
 assert(closed==1&&cleared==1&&saved==0&&s_m.count==0&&!s_m.viewing());
 assert(!s_loaderPainted&&!s_noticeUntil&&s_thumbnailIndex==-1);
 assert(!std::strcmp(s_resumePath,"/videos/fixture.avi"));
 flow::loaded(s_m,1);s_browsePending=true;exitApp();
 assert(saved==1&&closed==2&&cleared==2&&!s_m.count);
 assert(runtimePolicy().allowIdleReturn&&!runtimePolicy().reportActivity);

}
'''
 (p/'test.cpp').write_text(code)
 subprocess.run(['c++','-std=c++17','-fsanitize=address,undefined','-I'+str(root/'include'),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('PASS Photos idle policy, cover selection, deferred card save and exit cleanup')
