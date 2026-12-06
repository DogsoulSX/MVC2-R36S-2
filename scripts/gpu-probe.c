#include <SDL.h>
#include <SDL_vulkan.h>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv){
 if(SDL_Init(SDL_INIT_VIDEO)<0){printf("SDL: %s\n",SDL_GetError());return 1;}
 int vk=argc>1 && argv[1][0]=='v';
 if(!vk){SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);}
 SDL_Window *w=SDL_CreateWindow("MVC2 GPU probe",0,0,640,480,vk?SDL_WINDOW_VULKAN:SDL_WINDOW_OPENGL);
 if(!w){printf("Window: %s\n",SDL_GetError());return 2;}
 printf("Video: %s\n",SDL_GetCurrentVideoDriver());
 if(!vk){SDL_GLContext c=SDL_GL_CreateContext(w);if(!c){printf("GLES: %s\n",SDL_GetError());return 3;} typedef const unsigned char *(*getstr)(unsigned);getstr s=(getstr)SDL_GL_GetProcAddress("glGetString");if(!s)return 4;printf("GL_VENDOR=%s\nGL_RENDERER=%s\nGL_VERSION=%s\n",s(0x1f00),s(0x1f01),s(0x1f02));SDL_GL_DeleteContext(c);}
 else {PFN_vkGetInstanceProcAddr get=(PFN_vkGetInstanceProcAddr)SDL_Vulkan_GetVkGetInstanceProcAddr();if(!get)return 5;PFN_vkCreateInstance create=(PFN_vkCreateInstance)get(NULL,"vkCreateInstance");unsigned n=0;if(!SDL_Vulkan_GetInstanceExtensions(w,&n,NULL))return 6;const char **ext=calloc(n,sizeof(*ext));if(!ext||!SDL_Vulkan_GetInstanceExtensions(w,&n,ext))return 7;VkApplicationInfo app={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.apiVersion=VK_API_VERSION_1_0};VkInstanceCreateInfo ci={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&app,.enabledExtensionCount=n,.ppEnabledExtensionNames=ext};VkInstance inst;VkResult r=create(&ci,NULL,&inst);printf("vkCreateInstance=%d\n",r);free(ext);if(r)return 8;VkSurfaceKHR surface;if(!SDL_Vulkan_CreateSurface(w,inst,&surface)){printf("Surface: %s\n",SDL_GetError());return 9;} PFN_vkEnumeratePhysicalDevices en=(PFN_vkEnumeratePhysicalDevices)get(inst,"vkEnumeratePhysicalDevices");PFN_vkGetPhysicalDeviceProperties prop=(PFN_vkGetPhysicalDeviceProperties)get(inst,"vkGetPhysicalDeviceProperties");PFN_vkGetPhysicalDeviceQueueFamilyProperties qp=(PFN_vkGetPhysicalDeviceQueueFamilyProperties)get(inst,"vkGetPhysicalDeviceQueueFamilyProperties");PFN_vkGetPhysicalDeviceSurfaceSupportKHR support=(PFN_vkGetPhysicalDeviceSurfaceSupportKHR)get(inst,"vkGetPhysicalDeviceSurfaceSupportKHR");n=0;r=en(inst,&n,NULL);printf("Devices=%u result=%d\n",n,r);if(r||!n)return 10;VkPhysicalDevice *d=calloc(n,sizeof(*d));if(!d||en(inst,&n,d))return 11;for(unsigned i=0;i<n;i++){VkPhysicalDeviceProperties p;prop(d[i],&p);printf("GPU=%s API=%u.%u.%u\n",p.deviceName,VK_VERSION_MAJOR(p.apiVersion),VK_VERSION_MINOR(p.apiVersion),VK_VERSION_PATCH(p.apiVersion));unsigned q=0;qp(d[i],&q,NULL);VkQueueFamilyProperties *a=calloc(q,sizeof(*a));if(!a)continue;qp(d[i],&q,a);for(unsigned j=0;j<q;j++){VkBool32 present=0;support(d[i],j,surface,&present);printf("queue %u graphics=%u present=%u\n",j,!!(a[j].queueFlags&VK_QUEUE_GRAPHICS_BIT),present);}free(a);}free(d);((PFN_vkDestroySurfaceKHR)get(inst,"vkDestroySurfaceKHR"))(inst,surface,NULL);((PFN_vkDestroyInstance)get(inst,"vkDestroyInstance"))(inst,NULL);}
 SDL_DestroyWindow(w);SDL_Quit();return 0;
}
