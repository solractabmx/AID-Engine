#pragma once
#include <cstddef>
#include <cstdint>
using GLenum=unsigned int;using GLuint=unsigned int;using GLint=int;using GLsizei=int;using GLsizeiptr=std::ptrdiff_t;using GLboolean=unsigned char;using GLfloat=float;using GLchar=char;
#define GL_ARRAY_BUFFER 0x8892
#define GL_BACK 0x0405
#define GL_BLEND 0x0BE2
#define GL_CCW 0x0901
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_COMPILE_STATUS 0x8B81
#define GL_CULL_FACE 0x0B44
#define GL_DEPTH_BITS 0x0D56
#define GL_DEPTH_BUFFER_BIT 0x0100
#define GL_DEPTH_TEST 0x0B71
#define GL_FALSE 0
#define GL_FLOAT 0x1406
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_LEQUAL 0x0203
#define GL_LINK_STATUS 0x8B82
#define GL_INFO_LOG_LENGTH 0x8B84
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_LINEAR 0x2601
#define GL_RGBA8 0x8058
#define GL_RENDERBUFFER 0x8D41
#define GL_DEPTH_COMPONENT24 0x81A6
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_DEPTH_ATTACHMENT 0x8D00
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_NEAREST 0x2600
#define GL_NO_ERROR 0
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_REPEAT 0x2901
#define GL_RGBA 0x1908
#define GL_SRC_ALPHA 0x0302
#define GL_STATIC_DRAW 0x88E4
#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_TRIANGLES 0x0004
#define GL_UNSIGNED_INT 0x1405
#define GL_TRUE 1
#define GL_UNPACK_ALIGNMENT 0x0CF5
#define GL_UNSIGNED_BYTE 0x1401
#define GL_VERTEX_SHADER 0x8B31
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
inline void glBindFramebuffer(GLenum,GLuint){} inline void glBindRenderbuffer(GLenum,GLuint){} inline GLenum glCheckFramebufferStatus(GLenum){return GL_FRAMEBUFFER_COMPLETE;} inline void glDeleteFramebuffers(GLsizei,const GLuint*){} inline void glDeleteRenderbuffers(GLsizei,const GLuint*){} inline void glFramebufferRenderbuffer(GLenum,GLenum,GLenum,GLuint){} inline void glFramebufferTexture2D(GLenum,GLenum,GLenum,GLuint,GLint){} inline void glGenFramebuffers(GLsizei n,GLuint*p){while(n--)*p++=1;} inline void glGenRenderbuffers(GLsizei n,GLuint*p){while(n--)*p++=1;} inline void glRenderbufferStorage(GLenum,GLenum,GLsizei,GLsizei){}
inline void glActiveTexture(GLenum){} inline void glAttachShader(GLuint,GLuint){} inline void glBindBuffer(GLenum,GLuint){} inline void glBindTexture(GLenum,GLuint){} inline void glBindVertexArray(GLuint){} inline void glBlendFunc(GLenum,GLenum){} inline void glBufferData(GLenum,GLsizeiptr,const void*,GLenum){} inline void glClear(GLenum){} inline void glClearColor(float,float,float,float){} inline void glCompileShader(GLuint){} inline GLuint glCreateProgram(){return 1;} inline GLuint glCreateShader(GLenum){return 1;} inline void glCullFace(GLenum){} inline void glDeleteBuffers(GLsizei,const GLuint*){} inline void glDeleteProgram(GLuint){} inline void glDeleteShader(GLuint){} inline void glDeleteTextures(GLsizei,const GLuint*){} inline void glDeleteVertexArrays(GLsizei,const GLuint*){} inline void glDepthFunc(GLenum){} inline void glDepthMask(GLboolean){} inline void glDisable(GLenum){} inline void glDrawArrays(GLenum,GLint,GLsizei){} inline void glDrawElements(GLenum,GLsizei,GLenum,const void*){} inline void glEnable(GLenum){} inline void glEnableVertexAttribArray(GLuint){} inline void glFrontFace(GLenum){} inline void glGenBuffers(GLsizei,GLuint*){} inline void glGenTextures(GLsizei,GLuint*){} inline void glGenVertexArrays(GLsizei,GLuint*){} inline GLenum glGetError(){return GL_NO_ERROR;} inline void glGetIntegerv(GLenum,GLint*){} inline void glGetProgramInfoLog(GLuint,GLsizei,GLsizei*,GLchar*){} inline void glGetProgramiv(GLuint,GLenum,GLint*){} inline void glGetShaderInfoLog(GLuint,GLsizei,GLsizei*,GLchar*){} inline void glGetShaderiv(GLuint,GLenum,GLint*){} inline GLint glGetUniformLocation(GLuint,const GLchar*){return 0;} inline void glLinkProgram(GLuint){} inline void glPixelStorei(GLenum,GLint){} inline void glShaderSource(GLuint,GLsizei,const GLchar*const*,const GLint*){} inline void glTexImage2D(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*){} inline void glTexParameteri(GLenum,GLenum,GLint){} inline void glUniform1f(GLint,float){} inline void glUniform1i(GLint,GLint){} inline void glUniform1iv(GLint,GLsizei,const GLint*){} inline void glUniform2f(GLint,float,float){} inline void glUniform2fv(GLint,GLsizei,const float*){} inline void glUniform3f(GLint,float,float,float){} inline void glUniform3fv(GLint,GLsizei,const float*){} inline void glUniform4f(GLint,float,float,float,float){} inline void glUniformMatrix3fv(GLint,GLsizei,GLboolean,const float*){} inline void glUniformMatrix4fv(GLint,GLsizei,GLboolean,const float*){} inline void glUseProgram(GLuint){} inline void glVertexAttribPointer(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*){} inline void glViewport(GLint,GLint,GLsizei,GLsizei){}
