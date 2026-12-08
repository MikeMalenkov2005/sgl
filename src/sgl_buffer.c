#include <sgl.h>

#include <glad/glad.h>

#include <stdarg.h>
#include <string.h>

static GLenum lut[3] = { 0, GL_ARRAY_BUFFER, GL_ELEMENT_ARRAY_BUFFER };

SGLbuffer sglCreateBuffer(uint type)
{
  SGLbuffer buffer = { 0 };
  if (type > 0 && type < 3)
  {
    glGenBuffers(1, &buffer._id);
    if (buffer._id) buffer.type = type;
    else fprintf(stderr, ERR"Failed to create an SGLbuffer!\n");
  }
  else fprintf(stderr, ERR"Invalid SGLbuffer type!\n");
  return buffer;
}

void sglDeleteBuffer(SGLbuffer *buffer)
{
  if (buffer)
  {
    glDeleteBuffers(1, &buffer->_id);
    memset(buffer, 0, sizeof(*buffer));
  }
}

bool sglSetBufferData(SGLbuffer *buffer, const void *data, size_t size)
{
  if (buffer && buffer->_id && buffer->type > 0 && buffer->type < 3)
  {
    glBindBuffer(lut[buffer->type], buffer->_id);
    glBufferData(lut[buffer->type], buffer->size = size, data, GL_STATIC_DRAW);
    glBindBuffer(lut[buffer->type], 0);
    return true;
  }
  return false;
}

void sglDrawBuffers(SGLbuffer *vbo, SGLbuffer *ibo, uint stride, ...)
{
  static int max;
  static GLenum lut1[8] =
  {
    0, GL_FLOAT, GL_INT, GL_SHORT, GL_BYTE,
    GL_UNSIGNED_INT, GL_UNSIGNED_SHORT, GL_UNSIGNED_BYTE
  };
  static unsigned int lut2[8] = { 0, 4, 4, 2, 1, 4, 2, 1 };
  
  va_list ap;
  size_t offset = 0;
  uint size, type, attrib, i;
  
  if (!max) glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &max);
  if (!vbo || !vbo->_id || !vbo->size || vbo->type != SGL_BUFFER_VERTEX) return;
  if (ibo && (!vbo->_id || !ibo->size || vbo->type != SGL_BUFFER_INDEX)) return;
  
  glBindBuffer(lut[vbo->type], vbo->_id);
  if (ibo) glBindBuffer(lut[ibo->type], ibo->_id);

  va_start(ap, stride);
  for (i = 0; i < (uint)max; ++i)
  {
    attrib = va_arg(ap, int);
    type = sglGetAttribType(attrib);
    if (!type) break;
    size = sglGetAttribSize(attrib);
    glEnableVertexAttribArray(i);
    if (type == SGL_ATTRIB_TYPE_FLOAT || !sglIsAttribInteger(attrib))
    {
      glVertexAttribPointer(i, size, lut1[type],
          sglIsAttribNormalized(attrib), stride, (void*)offset);
    }
    else glVertexAttribIPointer(i, size, lut1[type], stride, (void*)offset);
    offset += lut2[type] * size;
  }
  va_end(ap);
  
  if (i)
  {
    if (ibo) glDrawElements(GL_TRIANGLES, ibo->size / 4, GL_UNSIGNED_INT, NULL);
    else glDrawArrays(GL_TRIANGLES, 0, vbo->size / (stride ? stride : offset));
  }
  
  while (i--) glDisableVertexAttribArray(i);
  if (ibo) glBindBuffer(lut[ibo->type], 0);
  glBindBuffer(lut[vbo->type], 0);
}

SGLvao sglCreateVAO(SGLbuffer *vbo, SGLbuffer *ibo, uint stride, ...)
{
  static int max;
  static GLenum lut1[8] =
  {
    0, GL_FLOAT, GL_INT, GL_SHORT, GL_BYTE,
    GL_UNSIGNED_INT, GL_UNSIGNED_SHORT, GL_UNSIGNED_BYTE
  };
  static unsigned int lut2[8] = { 0, 4, 4, 2, 1, 4, 2, 1 };
  
  va_list ap;
  size_t offset = 0;
  SGLvao vao = { 0 };
  uint size, type, attrib, i;
  
  if (!max) glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &max);
  if (!vbo || !vbo->_id || vbo->type != SGL_BUFFER_VERTEX)
  {
    fprintf(stderr, ERR"Invalid VBO!\n");
    return vao;
  }
  if (ibo && (!vbo->_id || vbo->type != SGL_BUFFER_INDEX))
  {
    fprintf(stderr, ERR"Invalid IBO!\n");
    return vao;
  }

  glGenVertexArrays(1, &vao._id);
  if (vao._id)
  {
    glBindVertexArray(vao._id);
    glBindBuffer(lut[vbo->type], vbo->_id);
    if (ibo) glBindBuffer(lut[ibo->type], ibo->_id);

    va_start(ap, stride);
    for (i = 0; i < (uint)max; ++i)
    {
      attrib = va_arg(ap, int);
      type = sglGetAttribType(attrib);
      if (!type) break;
      size = sglGetAttribSize(attrib);
      glEnableVertexAttribArray(i);
      if (type == SGL_ATTRIB_TYPE_FLOAT || !sglIsAttribInteger(attrib))
      {
        glVertexAttribPointer(i, size, lut1[type],
            sglIsAttribNormalized(attrib), stride, (void*)offset);
      }
      else glVertexAttribIPointer(i, size, lut1[type], stride, (void*)offset);
      offset += lut2[type] * size;
    }
    va_end(ap);
    
    vao.stride = stride ? stride : offset;
    vao.vbo = vbo;
    vao.ibo = ibo;

    glBindVertexArray(0);
    if (!vao.stride)
    {
      fprintf(stderr, ERR"The VAO has no valid attributes!\n");
      glDeleteVertexArrays(1, &vao._id);
      memset(&vao, 0, sizeof(vao));
    }
  }
  else fprintf(stderr, ERR"Failed to create a VAO!\n");
  return vao;
}

void sglDeleteVAO(SGLvao *vao)
{
  if (vao)
  {
    glDeleteVertexArrays(1, &vao->_id);
    memset(vao, 0, sizeof(*vao));
  }
}

void sglDrawVAO(SGLvao *vao)
{
  if (vao && vao->_id && vao->vbo->size && (!vao->ibo || vao->ibo->size))
  {
    glBindVertexArray(vao->_id);
    if (vao->ibo)
    {
      glDrawElements(GL_TRIANGLES, vao->ibo->size / 4, GL_UNSIGNED_INT, NULL);
    }
    else glDrawArrays(GL_TRIANGLES, 0, vao->vbo->size / vao->stride);
    glBindVertexArray(0);
  }
}

