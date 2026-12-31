/* scl.c：文件装载与 IED/AP 名字。 */
/* 读入整个 SCL 文件。调用方释放 *buf。 */
static int scl_read_file(const char *path, char **buf, size_t *n) {
  FILE *f;
  long sz;
  if (!path || !buf || !n) return IEC_ERR_ARG;
  *buf = NULL;
  *n = 0;
  f = iec_fopen(path, "rb");
  if (!f) return IEC_ERR_IO;
  if (fseek(f, 0, SEEK_END) != 0) {
    fclose(f);
    return IEC_ERR_IO;
  }
  sz = ftell(f);
  if (sz < 0) {
    fclose(f);
    return IEC_ERR_IO;
  }
  rewind(f);
  *buf = (char *)malloc((size_t)sz + 1);
  if (!*buf) {
    fclose(f);
    return IEC_ERR_NOMEM;
  }
  *n = fread(*buf, 1, (size_t)sz, f);
  fclose(f);
  (*buf)[*n] = 0;
  return IEC_OK;
}

/* 解析 SCL 根。成功后调用方 xml_free。 */
static int scl_parse_root(const char *xml, size_t len, XmlEl **root_out) {
  char *copy;
  XmlEl *root = NULL;
  const char *p;
  XmlEl *use;
  if (!xml || !root_out) return IEC_ERR_ARG;
  if (!iec_utf8_ok((const uint8_t *)xml, len)) return IEC_ERR_PARSE; /* SCL 正文必须是合法 UTF-8，且不能夹 0 */
  *root_out = NULL;
  copy = (char *)malloc(len + 1);
  if (!copy) return IEC_ERR_NOMEM;
  memcpy(copy, xml, len);
  copy[len] = 0;
  p = copy;
  if (len >= 3 && (unsigned char)p[0] == 0xef) p += 3;
  p = parse_el(p, &root);
  if (p) {
    p = skip_ws(p);
    while (p && (strncmp(p, "<!--", 4) == 0 || strncmp(p, "<?", 2) == 0)) {
      if (strncmp(p, "<!--", 4) == 0) {
        p = strstr(p, "-->");
        if (!p) break;
        p += 3;
      } else {
        p = strstr(p, "?>");
        if (!p) break;
        p += 2;
      }
      p = skip_ws(p);
    }
  }
  if (!root || !p || *p) {
    xml_free(root);
    free(copy);
    return IEC_ERR_PARSE; /* 根后面不能剩半截 */
  }
  free(copy);
  if (!root) return IEC_ERR_PARSE;
  use = root;
  if (strcmp(root->name, "SCL") != 0) {
    use = child_named(root, "SCL");
    if (!use) {
      xml_free(root);
      return IEC_ERR_PARSE;
    }
  }
  *root_out = root;
  (void)use;
  return IEC_OK;
}

/* 从已解析根取出要用的 SCL 节点。 */
static XmlEl *scl_root_el(XmlEl *root) {
  if (!root) return NULL;
  if (strcmp(root->name, "SCL") == 0) return root;
  return child_named(root, "SCL");
}

/* 检查一个 IED 的结构：Services 至多一次，至少一个 AccessPoint，
   Server / ServerAt / LN 互斥，ServerAt 指向本 IED 的 AP，KDC 带必填名。
   没选中装入的 IED 也要过这些检查。 */
static int ied_struct_ok(IecModel *m, XmlEl *ied) {
  XmlEl *a, *b, *kdc, *ch;
  int nap = 0, nsvc = 0;
  if (!m || !ied) return IEC_ERR_PARSE;
  if (attr(ied, "engRight") && attr(ied, "engRight")[0] && strcmp(attr(ied, "engRight"), "full") != 0 &&
      strcmp(attr(ied, "engRight"), "fix") != 0 && strcmp(attr(ied, "engRight"), "dataflow") != 0)
    return IEC_ERR_PARSE;
  if (attr(ied, "originalSclVersion") && attr(ied, "originalSclVersion")[0]) {
    const char *ov = attr(ied, "originalSclVersion");
    if (strlen(ov) != 4 || ov[0] != '2' || ov[1] < '0' || ov[1] > '2' || ov[2] < '0' || ov[2] > '9' ||
        ov[3] < '0' || ov[3] > '9')
      return IEC_ERR_PARSE;
  }
  if (attr(ied, "originalSclRevision") && attr(ied, "originalSclRevision")[0]) {
    const char *orv = attr(ied, "originalSclRevision");
    if (orv[1] || orv[0] < 'A' || orv[0] > 'Z') return IEC_ERR_PARSE;
  }
  if (attr(ied, "originalSclRelease") && attr(ied, "originalSclRelease")[0]) {
    uint32_t rel = 0;
    if (scl_u32(attr(ied, "originalSclRelease"), &rel) != 0 || rel < 1 || rel > 255) return IEC_ERR_PARSE;
  }
  for (ch = ied->child; ch; ch = ch->next)
    if (strcmp(ch->name, "Services") == 0) nsvc++;
  if (nsvc > 1) return IEC_ERR_PARSE; /* IED 的 Services 只能有一个 */
  for (a = ied->child; a; a = a->next) {
    const char *na;
    int nsv = 0, nsat = 0, nln = 0, napsvc = 0;
    int bv = 0;
    if (strcmp(a->name, "AccessPoint") != 0) continue;
    nap++;
    na = attr(a, "name");
    if (!na || !na[0]) return IEC_ERR_PARSE;
    if (m->scl_edition >= IEC_EDITION_2) {
      if (!name_ap_ok(na)) return IEC_ERR_PARSE;
      if (name_over(na, m->scl_edition >= IEC_EDITION_2_1 ? 32u : 64u)) return IEC_ERR_PARSE;
    }
    if (scl_bool_attr(attr(a, "router"), &bv) < 0 || scl_bool_attr(attr(a, "clock"), &bv) < 0 ||
        scl_bool_attr(attr(a, "kdc"), &bv) < 0)
      return IEC_ERR_PARSE;
    for (ch = a->child; ch; ch = ch->next) {
      if (strcmp(ch->name, "Server") == 0) nsv++;
      else if (strcmp(ch->name, "ServerAt") == 0) nsat++;
      else if (strcmp(ch->name, "LN") == 0) nln++;
      else if (strcmp(ch->name, "Services") == 0) napsvc++;
    }
    if (nsv > 1 || nsat > 1 || napsvc > 1) return IEC_ERR_PARSE;
    if ((nsv ? 1 : 0) + (nsat ? 1 : 0) + (nln ? 1 : 0) > 1)
      return IEC_ERR_PARSE; /* AccessPoint 的 Server、ServerAt、LN 只能选一种 */
    if (nsat) {
      const char *sap = attr(child_named(a, "ServerAt"), "apName");
      int hit = 0;
      if (!sap || !sap[0]) return IEC_ERR_PARSE;
      if (m->scl_edition >= IEC_EDITION_2 && !name_ap_ok(sap)) return IEC_ERR_PARSE;
      for (b = ied->child; b; b = b->next) {
        if (strcmp(b->name, "AccessPoint") == 0 && attr(b, "name") && strcmp(attr(b, "name"), sap) == 0) hit = 1;
      }
      if (!hit) return IEC_ERR_PARSE;
    }
    for (b = a->next; b; b = b->next) {
      const char *nb;
      if (strcmp(b->name, "AccessPoint") != 0) continue;
      nb = attr(b, "name");
      if (nb && strcmp(na, nb) == 0) return IEC_ERR_PARSE;
    }
  }
  if (nap < 1) return IEC_ERR_PARSE;
  for (kdc = ied->child; kdc; kdc = kdc->next) {
    const char *ki, *ka;
    if (strcmp(kdc->name, "KDC") != 0) continue;
    ki = attr(kdc, "iedName");
    ka = attr(kdc, "apName");
    if (!ki || !ki[0] || !ka || !ka[0]) return IEC_ERR_PARSE;
    if (m->scl_edition >= IEC_EDITION_2 && (!name_ied_ok(ki) || !name_ap_ok(ka))) return IEC_ERR_PARSE;
  }
  return IEC_OK;
}

/* SCL 根下该元素至多出现一次。没出现也算通过。 */
static int scl_root_once(XmlEl *root, const char *name) {
  XmlEl *c;
  int n = 0;
  if (!root || !name) return IEC_ERR_PARSE;
  for (c = root->child; c; c = c->next)
    if (strcmp(c->name, name) == 0) n++;
  return n > 1 ? IEC_ERR_PARSE : IEC_OK;
}

/* 元素下该子节点至多 maxn 个。 */
static int xml_at_most(XmlEl *el, const char *name, int maxn) {
  XmlEl *c;
  int n = 0;
  if (!el || !name || maxn < 0) return IEC_ERR_PARSE;
  for (c = el->child; c; c = c->next)
    if (strcmp(c->name, name) == 0) n++;
  return n > maxn ? IEC_ERR_PARSE : IEC_OK;
}

/* 解析 SCL 文本并装入指定 IED / AccessPoint。ied/ap 空表示第一个。
   model 模型句柄；xml SCL 文本；len 字节长度；ied IED 名；ap AccessPoint 名。 */
int iec_model_load_memory_ied(IecModel *model, const char *xml, size_t len, const char *ied, const char *ap) {
  iec_model_lock(model);

  XmlEl *root = NULL;
  XmlEl *scl;
  int rc;
  if (!model || !xml) {
   iec_model_unlock(model);
   return IEC_FAIL(IEC_ERR_ARG, "model or xml is null");
 }

  if (model->nld > 0 || model->ied[0]) {
   iec_model_unlock(model);
   return IEC_FAIL(IEC_ERR_STATE, "model already loaded");
 }
 /* 同一模型只能装一次 */
  rc = scl_parse_root(xml, len, &root);
  if (rc != IEC_OK) {
   iec_model_unlock(model);
   return IEC_FAIL(rc, "xml has no root");
 }

  scl = scl_root_el(root);
  if (!scl) {
    xml_free(root);
    { iec_model_unlock(model); return IEC_FAIL(IEC_ERR_PARSE, "root is not SCL"); }
  }
  rc = load_tree(model, scl, ied, ap);
  if (rc == IEC_OK) rc = bind_sub_refs(model, scl); /* 对端 ExtRef 的 APPID/confRev 和数据集 */
  xml_free(root);
  if (rc != IEC_OK) {
    iec_model_reset(model); /* 失败不留半棵树 */
    { iec_model_unlock(model); return IEC_FAIL(rc, "SCL tree failed, %u bytes", (unsigned)len); }
  }
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 解析 SCL 文本并装入模型。未指定 IED 时取第一个 IED 的第一个带 Server 的 AccessPoint。
   model 模型句柄；xml SCL 文本；len 字节长度。 */
int iec_model_load_memory(IecModel *model, const char *xml, size_t len) {
  iec_model_lock(model);

  {
    iec_model_unlock(model);
    return iec_model_load_memory_ied(model, xml, len, NULL, NULL);
  }

}

/* 读入整个文件再调用内存装入。
   model 模型句柄；path SCL 文件路径；ied IED 名，空为第一个；ap AccessPoint 名，空为第一个。 */
int iec_model_load_file_ied(IecModel *model, const char *path, const char *ied, const char *ap) {
  iec_model_lock(model);

  char *buf = NULL;
  size_t n = 0;
  int rc;
  if (!model || !path) {
   iec_model_unlock(model);
   return IEC_FAIL(IEC_ERR_ARG, "model or path is null");
 }

  rc = scl_read_file(path, &buf, &n);
  if (rc != IEC_OK) {
   iec_model_unlock(model);
   return IEC_FAIL(rc, "cannot open %s", path);
 }

  rc = iec_model_load_memory_ied(model, buf, n, ied, ap);
  free(buf);
  if (rc != IEC_OK) {
   iec_model_unlock(model);
   return rc;
 }

  IEC_INFO("loaded %s", path);
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 读入整个文件再调用内存装入。
   model 模型句柄；path SCL 文件路径。 */
int iec_model_load_file(IecModel *model, const char *path) {
  iec_model_lock(model);

  {
    iec_model_unlock(model);
    return iec_model_load_file_ied(model, path, NULL, NULL);
  }

}

/* 往多行缓冲追加一个名字。装不下失败，不截断。 */
static int scl_put_name(char *buf, size_t cap, size_t *used, const char *name) {
  size_t n = name ? strlen(name) : 0;
  if (!buf || !used || cap < 2) return IEC_ERR_ARG;
  if (*used + n + 2 > cap) return IEC_ERR_ARG;
  if (n) memcpy(buf + *used, name, n);
  *used += n;
  buf[(*used)++] = '\n';
  buf[*used] = 0;
  return IEC_OK;
}

/* 列出 SCL 里全部 IED 名，每行一个。 */
int iec_scl_ied_names(const char *xml, size_t len, char *buf, size_t cap) {
  XmlEl *root = NULL, *scl, *ied;
  size_t used = 0;
  int rc;
  if (buf && cap) buf[0] = 0;
  if (!xml || !buf || cap < 2) return IEC_ERR_ARG;
  rc = scl_parse_root(xml, len, &root);
  if (rc != IEC_OK) return rc;
  scl = scl_root_el(root);
  if (!scl) {
    xml_free(root);
    return IEC_ERR_PARSE;
  }
  for (ied = scl->child; ied; ied = ied->next) {
    const char *nm;
    if (strcmp(ied->name, "IED") != 0) continue;
    nm = attr(ied, "name") ? attr(ied, "name") : "";
    if (scl_put_name(buf, cap, &used, nm) != IEC_OK) {
      xml_free(root);
      return IEC_ERR_ARG;
    }
  }
  xml_free(root);
  return IEC_OK;
}

/* 列出某个 IED 的 AccessPoint 名。ied 空表示第一个 IED。 */
int iec_scl_ap_names(const char *xml, size_t len, const char *ied, char *buf, size_t cap) {
  XmlEl *root = NULL, *scl, *el, *hit = NULL;
  size_t used = 0;
  int rc;
  if (buf && cap) buf[0] = 0;
  if (!xml || !buf || cap < 2) return IEC_ERR_ARG;
  rc = scl_parse_root(xml, len, &root);
  if (rc != IEC_OK) return rc;
  scl = scl_root_el(root);
  if (!scl) {
    xml_free(root);
    return IEC_ERR_PARSE;
  }
  for (el = scl->child; el; el = el->next) {
    const char *nm;
    if (strcmp(el->name, "IED") != 0) continue;
    nm = attr(el, "name") ? attr(el, "name") : "";
    if (ied && ied[0]) {
      if (strcmp(nm, ied) == 0) {
        hit = el;
        break;
      }
    } else {
      hit = el;
      break;
    }
  }
  if (!hit) {
    xml_free(root);
    return IEC_ERR_NOT_FOUND;
  }
  for (el = hit->child; el; el = el->next) {
    const char *nm;
    if (strcmp(el->name, "AccessPoint") != 0) continue;
    nm = attr(el, "name") ? attr(el, "name") : "";
    if (scl_put_name(buf, cap, &used, nm) != IEC_OK) {
      xml_free(root);
      return IEC_ERR_ARG;
    }
  }
  xml_free(root);
  return IEC_OK;
}

/* 从文件列出 IED 名。 */
int iec_scl_ied_names_file(const char *path, char *buf, size_t cap) {
  char *xml = NULL;
  size_t n = 0;
  int rc;
  if (!path) return IEC_ERR_ARG;
  rc = scl_read_file(path, &xml, &n);
  if (rc != IEC_OK) return rc;
  rc = iec_scl_ied_names(xml, n, buf, cap);
  free(xml);
  return rc;
}

/* 从文件列出 AccessPoint 名。 */
int iec_scl_ap_names_file(const char *path, const char *ied, char *buf, size_t cap) {
  char *xml = NULL;
  size_t n = 0;
  int rc;
  if (!path) return IEC_ERR_ARG;
  rc = scl_read_file(path, &xml, &n);
  if (rc != IEC_OK) return rc;
  rc = iec_scl_ap_names(xml, n, ied, buf, cap);
  free(xml);
  return rc;
}
