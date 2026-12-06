/* Experimental GLES shader adapter for the existing PVR list renderer. */
static RD_GL_PROC es_proc;
static GLuint es_program;
static int es_active, es_client, es_matrix, es_alpha, es_on[4], es_key[4];
static float es_color[4][4], es_projection[16];
static GLuint es_vbo, es_ibo;
static const unsigned char* es_ptr[5];
static int es_n[5], es_stride[5], es_type[5], es_norm[5], es_enabled[5];
static GLint es_m, es_modes, es_offset, es_fog, es_alpha_loc;
#define ES_FUNCS(X) \
 X(GLuint,CreateShader,(GLenum)) X(void,ShaderSource,(GLuint,GLsizei,const char* const*,const GLint*)) \
 X(void,CompileShader,(GLuint)) X(void,GetShaderiv,(GLuint,GLenum,GLint*)) X(void,GetShaderInfoLog,(GLuint,GLsizei,GLsizei*,char*)) \
 X(GLuint,CreateProgram,(void)) X(void,AttachShader,(GLuint,GLuint)) X(void,BindAttribLocation,(GLuint,GLuint,const char*)) \
 X(void,LinkProgram,(GLuint)) X(void,GetProgramiv,(GLuint,GLenum,GLint*)) X(void,GetProgramInfoLog,(GLuint,GLsizei,GLsizei*,char*)) \
 X(void,DeleteShader,(GLuint)) X(void,DeleteProgram,(GLuint)) X(void,UseProgram,(GLuint)) \
 X(GLint,GetUniformLocation,(GLuint,const char*)) X(void,Uniform1i,(GLint,GLint)) X(void,Uniform4i,(GLint,GLint,GLint,GLint,GLint)) \
 X(void,Uniform4fv,(GLint,GLsizei,const GLfloat*)) X(void,UniformMatrix4fv,(GLint,GLsizei,GLboolean,const GLfloat*)) \
 X(void,VertexAttribPointer,(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*)) X(void,EnableVertexAttribArray,(GLuint)) \
 X(void,DisableVertexAttribArray,(GLuint)) X(void,ActiveTexture,(GLenum)) X(void,Enable,(GLenum)) X(void,Disable,(GLenum)) \
 X(void,GenBuffers,(GLsizei,GLuint*)) X(void,BindBuffer,(GLenum,GLuint)) X(void,BufferData,(GLenum,ptrdiff_t,const void*,GLenum)) \
 X(void,ClearDepthf,(GLfloat)) X(void,GetIntegerv,(GLenum,GLint*)) X(void,DrawArrays,(GLenum,GLint,GLsizei)) \
 X(void,DrawElements,(GLenum,GLsizei,GLenum,const void*))
#define ES_DECL(r,n,a) static r (*es_##n) a;
ES_FUNCS(ES_DECL)
#undef ES_DECL
static GLuint es_shader(GLenum type,const char* src){
 GLuint s=es_CreateShader(type); GLint ok=0; char log[1024]={0};
 es_ShaderSource(s,1,&src,NULL); es_CompileShader(s); es_GetShaderiv(s,0x8B81,&ok);
 if(!ok){es_GetShaderInfoLog(s,sizeof log,NULL,log);fprintf(stderr,"GLES shader: %s\n",log);es_DeleteShader(s);return 0;} return s;
}
static int es_init(RD_GL_PROC proc){
 es_proc=proc;
#define ES_LOAD(r,n,a) es_##n=(r (*)a)proc("gl" #n); if(!es_##n){fprintf(stderr,"GLES missing %s\n",#n);return 0;}
 ES_FUNCS(ES_LOAD)
#undef ES_LOAD
 const char* vs="attribute vec4 p,c;attribute vec2 t0,t1,t2;uniform mat4 m;varying mediump vec4 col;varying mediump vec2 uv,fuv;void main(){gl_Position=m*p;col=c;uv=t0;fuv=t2;}";
 const char* fs="precision mediump float;varying mediump vec4 col;varying mediump vec2 uv,fuv;uniform sampler2D tex,fogtex;uniform ivec4 modes;uniform vec4 offc,fogc;uniform int punch;void main(){vec4 c=col;if(modes.x>0){vec4 t=texture2D(tex,uv);int k=modes.x;bool a=k>=5&&k<=8;if(!a)t.a=1.0;if(k==1||k==5||k==300)c=t;else if(k==2||k==6)c=vec4(t.rgb*col.rgb,t.a);else if(k==3||k==7)c=vec4(mix(col.rgb,t.rgb,t.a),col.a);else c=t*col;}if(modes.y==100)c.rgb=clamp(c.rgb+offc.rgb,0.0,1.0);if(modes.z==200||modes.z==201){float f=texture2D(fogtex,fuv).a;if(modes.z==201)c=vec4(fogc.rgb,f);else c.rgb=mix(c.rgb,fogc.rgb,f);}if(punch!=0&&c.a<0.50196)discard;gl_FragColor=c;}";
 GLuint v=es_shader(0x8B31,vs),f=es_shader(0x8B30,fs); GLint ok=0;char log[1024]={0};
 if(!v||!f){if(v)es_DeleteShader(v);if(f)es_DeleteShader(f);return 0;}
 es_program=es_CreateProgram();es_AttachShader(es_program,v);es_AttachShader(es_program,f);
 es_BindAttribLocation(es_program,0,"p");es_BindAttribLocation(es_program,1,"c");es_BindAttribLocation(es_program,2,"t0");es_BindAttribLocation(es_program,3,"t1");es_BindAttribLocation(es_program,4,"t2");
 es_LinkProgram(es_program);es_DeleteShader(v);es_DeleteShader(f);es_GetProgramiv(es_program,0x8B82,&ok);
 if(!ok){es_GetProgramInfoLog(es_program,sizeof log,NULL,log);fprintf(stderr,"GLES link: %s\n",log);es_DeleteProgram(es_program);es_program=0;return 0;}
 es_UseProgram(es_program);es_m=es_GetUniformLocation(es_program,"m");es_modes=es_GetUniformLocation(es_program,"modes");es_offset=es_GetUniformLocation(es_program,"offc");es_fog=es_GetUniformLocation(es_program,"fogc");es_alpha_loc=es_GetUniformLocation(es_program,"punch");
 es_GenBuffers(1,&es_vbo);es_GenBuffers(1,&es_ibo);es_Uniform1i(es_GetUniformLocation(es_program,"tex"),0);es_Uniform1i(es_GetUniformLocation(es_program,"fogtex"),2);return 1;
}
static void es_active_fn(GLenum n){es_active=n-GL_TEXTURE0;es_ActiveTexture(n);}
static void es_client_fn(GLenum n){es_client=n-GL_TEXTURE0;}
static void es_enable_fn(GLenum n){if(n==GL_TEXTURE_2D){if(es_active<4)es_on[es_active]=1;}else if(n==GL_ALPHA_TEST)es_alpha=1;else if(n!=GL_LIGHTING&&n!=GL_FOG&&n!=GL_TEXTURE_RECTANGLE)es_Enable(n);}
static void es_disable_fn(GLenum n){if(n==GL_TEXTURE_2D){if(es_active<4)es_on[es_active]=0;}else if(n==GL_ALPHA_TEST)es_alpha=0;else if(n!=GL_LIGHTING&&n!=GL_FOG&&n!=GL_TEXTURE_RECTANGLE)es_Disable(n);}
static void es_clear(double d){es_ClearDepthf((float)d);}
static void es_hint(GLenum a,GLenum b){(void)a;(void)b;}
static void es_alpha_fn(GLenum a,GLfloat b){(void)a;(void)b;}
static void es_shade(GLenum a){(void)a;}
static void es_matrix_fn(GLenum a){es_matrix=a;}
static void es_identity(void){}
static void es_load(const GLfloat* m){if(es_matrix==GL_PROJECTION)memcpy(es_projection,m,sizeof es_projection);}
static void es_envi(GLenum a,GLenum b,GLint c){(void)a;(void)b;(void)c;}
static void es_envf(GLenum a,GLenum b,GLfloat c){(void)a;(void)b;(void)c;}
static void es_envfv(GLenum a,GLenum b,const GLfloat* c){(void)a;if(b==GL_TEXTURE_ENV_COLOR&&es_active<4)memcpy(es_color[es_active],c,16);}
static int es_attr(GLenum a){return a==GL_VERTEX_ARRAY?0:a==GL_COLOR_ARRAY?1:2+es_client;}
static void es_array_on(GLenum a){int i=es_attr(a);if(i<5){es_enabled[i]=1;es_EnableVertexAttribArray(i);}}
static void es_array_off(GLenum a){int i=es_attr(a);if(i<5){es_enabled[i]=0;es_DisableVertexAttribArray(i);}}
static void es_pointer(int i,GLint n,GLenum t,int norm,GLsizei stride,const void* p){es_ptr[i]=p;es_n[i]=n;es_type[i]=t;es_norm[i]=norm;es_stride[i]=stride;}
static void es_vertex(GLint n,GLenum t,GLsizei s,const void* p){es_pointer(0,n,t,0,s,p);}
static void es_col(GLint n,GLenum t,GLsizei s,const void* p){es_pointer(1,n,t,1,s,p);}
static void es_coord(GLint n,GLenum t,GLsizei s,const void* p){if(es_client<3)es_pointer(2+es_client,n,t,0,s,p);}
static void es_upload_range(unsigned first,unsigned count){
 es_BindBuffer(0x8892,es_vbo);es_BufferData(0x8892,(ptrdiff_t)count*es_stride[0],es_ptr[0]+(size_t)first*es_stride[0],0x88E0);
 for(int i=0;i<5;i++)if(es_enabled[i]&&es_ptr[i])es_VertexAttribPointer(i,es_n[i],es_type[i],es_norm[i],es_stride[i],(const void*)(uintptr_t)(es_ptr[i]-es_ptr[0]));
}
static void es_get(GLenum n,GLint* p){if(n==GL_MAX_TEXTURE_UNITS)*p=3;else es_GetIntegerv(n,p);}
static void es_prepare(void){es_UseProgram(es_program);es_UniformMatrix4fv(es_m,1,0,es_projection);es_Uniform4i(es_modes,es_on[0]?es_key[0]:0,es_on[1]?es_key[1]:0,es_on[2]?es_key[2]:0,0);es_Uniform4fv(es_offset,1,es_color[1]);es_Uniform4fv(es_fog,1,es_color[2]);es_Uniform1i(es_alpha_loc,es_alpha);}
static void es_draw(GLenum m,GLint f,GLsizei n){if(n<=0)return;es_prepare();es_upload_range(f,n);es_BindBuffer(0x8893,0);es_DrawArrays(m,0,n);}
static void es_elements(GLenum m,GLsizei n,GLenum t,const void* p){
 if(n<=0)return;
 const unsigned* ix=p;unsigned min=ix[0],max=ix[0];
 for(int i=1;i<n;i++){if(ix[i]>max)max=ix[i];if(ix[i]<min)min=ix[i];}
 static unsigned* adjusted;static size_t capacity;
 if(min && !getenv("MVC2_GPU_FULL_UPLOAD")){
  if((size_t)n>capacity){unsigned* next=realloc(adjusted,(size_t)n*sizeof *next);if(next){adjusted=next;capacity=n;}}
  if((size_t)n<=capacity){for(int i=0;i<n;i++)adjusted[i]=ix[i]-min;p=adjusted;}else min=0;
 }else min=0;
 es_prepare();es_upload_range(min,max-min+1);es_BindBuffer(0x8893,es_ibo);es_BufferData(0x8893,(ptrdiff_t)n*4,p,0x88E0);es_DrawElements(m,n,t,0);
}
static void es_use(GLuint p){(void)p;es_UseProgram(es_program);}
static void* es_lookup(const char* n){
#define MAP(a,b) if(!strcmp(n,"gl" #a))return (void*)b;
 MAP(ActiveTexture,es_active_fn) MAP(ClientActiveTexture,es_client_fn) MAP(Enable,es_enable_fn) MAP(Disable,es_disable_fn) MAP(ClearDepth,es_clear) MAP(Hint,es_hint) MAP(AlphaFunc,es_alpha_fn) MAP(ShadeModel,es_shade) MAP(MatrixMode,es_matrix_fn) MAP(LoadIdentity,es_identity) MAP(LoadMatrixf,es_load) MAP(TexEnvi,es_envi) MAP(TexEnvf,es_envf) MAP(TexEnvfv,es_envfv) MAP(EnableClientState,es_array_on) MAP(DisableClientState,es_array_off) MAP(VertexPointer,es_vertex) MAP(ColorPointer,es_col) MAP(TexCoordPointer,es_coord) MAP(GetIntegerv,es_get) MAP(DrawArrays,es_draw) MAP(DrawElements,es_elements) MAP(UseProgram,es_use)
#undef MAP
 return es_proc(n);
}
