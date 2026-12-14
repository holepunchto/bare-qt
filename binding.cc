#include <assert.h>
#include <bare.h>
#include <js.h>
#include <string>
#include <utf.h>
#include <vector>

#include <QGuiApplication>
#include <QHash>
#include <QJSEngine>
#include <QJSValue>
#include <QMetaMethod>
#include <QMetaProperty>
#include <QPointF>
#include <QPointer>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QRectF>
#include <QSet>
#include <QSizeF>
#include <QUrl>

// Qt keeps the meta-type interfaces of its builtin types hidden, as every
// library gets a copy of them, and only a shared build of Qt declares them for
// export. Against the static Qt of the runtime, the addon defines its own copy
// just as QtCore does in qmetatype.cpp.
#include <QtCore>

namespace QtPrivate {
#define V(TypeName, Id, Name) \
  template class QMetaTypeForType<Name>; \
  template struct QMetaTypeInterfaceWrapper<Name>;
QT_FOR_EACH_STATIC_PRIMITIVE_NON_VOID_TYPE(V)
QT_FOR_EACH_STATIC_PRIMITIVE_POINTER(V)
QT_FOR_EACH_STATIC_CORE_CLASS(V)
QT_FOR_EACH_STATIC_CORE_POINTER(V)
QT_FOR_EACH_STATIC_CORE_TEMPLATE(V)
#undef V
} // namespace QtPrivate

namespace {

struct bare_qt_t;

struct bare_qt_connection_t : QObject {
  bare_qt_t *addon;
  QMetaMethod signal;
  js_ref_t *callback;

  bare_qt_connection_t(bare_qt_t *addon, QObject *sender, QMetaMethod signal, js_ref_t *callback);

  ~bare_qt_connection_t() override;

  int
  qt_metacall(QMetaObject::Call call, int id, void **argv) override;
};

struct bare_qt_t {
  js_env_t *env;
  js_ref_t *constructor;
  QHash<QObject *, js_ref_t *> wrappers;
  QSet<bare_qt_connection_t *> connections;
  QHash<QQmlEngine *, QList<QPointer<QObject>>> engines;
  QObject context;
  bool detached = false;
};

// The connection is made by index to the first method past those of QObject,
// which has no slot of its own there, so the signal lands in qt_metacall()
// below. This is the dynamic slot that the meta-object system allows for
// receivers without a static meta-object.
const int bare_qt__slot = QObject::staticMetaObject.methodCount();

js_value_t *
bare_qt__to_js(bare_qt_t *addon, const QVariant &value);

void
bare_qt__call(js_env_t *env, js_value_t *fn, size_t argc, js_value_t *const argv[]) {
  int err;

  js_value_t *receiver;
  err = js_get_undefined(env, &receiver);
  assert(err == 0);

  err = js_call_function(env, receiver, fn, argc, argv, nullptr);

  if (err == js_pending_exception) {
    js_value_t *error;
    err = js_get_and_clear_last_exception(env, &error);
    assert(err == 0);

    err = js_fatal_exception(env, error);
    assert(err == 0);
  }
}

bare_qt_connection_t::bare_qt_connection_t(bare_qt_t *addon, QObject *sender, QMetaMethod signal, js_ref_t *callback)
    : QObject(sender),
      addon(addon),
      signal(signal),
      callback(callback) {
  addon->connections.insert(this);

  QMetaObject::connect(sender, signal.methodIndex(), this, bare_qt__slot, Qt::DirectConnection);
}

bare_qt_connection_t::~bare_qt_connection_t() {
  if (addon->detached) return;

  addon->connections.remove(this);

  int err = js_delete_reference(addon->env, callback);
  assert(err == 0);
}

int
bare_qt_connection_t::qt_metacall(QMetaObject::Call call, int id, void **argv) {
  id = QObject::qt_metacall(call, id, argv);

  if (id < 0 || call != QMetaObject::InvokeMetaMethod) return id;

  if (addon->detached) return -1;

  int err;

  js_env_t *env = addon->env;

  js_handle_scope_t *scope;
  err = js_open_handle_scope(env, &scope);
  assert(err == 0);

  std::vector<js_value_t *> args;

  for (int i = 0, n = signal.parameterCount(); i < n; i++) {
    args.push_back(bare_qt__to_js(addon, QVariant(signal.parameterMetaType(i), argv[i + 1])));
  }

  js_value_t *fn;
  err = js_get_reference_value(env, callback, &fn);
  assert(err == 0);

  bare_qt__call(env, fn, args.size(), args.data());

  err = js_close_handle_scope(env, scope);
  assert(err == 0);

  return -1;
}

js_value_t *
bare_qt__string(js_env_t *env, const QString &value) {
  int err;

  js_value_t *result;
  err = js_create_string_utf16le(env, reinterpret_cast<const utf16_t *>(value.utf16()), value.size(), &result);
  assert(err == 0);

  return result;
}

QString
bare_qt__qstring(js_env_t *env, js_value_t *value) {
  int err;

  size_t len;
  err = js_get_value_string_utf16le(env, value, nullptr, 0, &len);
  assert(err == 0);

  QString result(len, Qt::Uninitialized);

  err = js_get_value_string_utf16le(env, value, reinterpret_cast<utf16_t *>(result.data()), len, nullptr);
  assert(err == 0);

  return result;
}

std::string
bare_qt__utf8(js_env_t *env, js_value_t *value) {
  int err;

  size_t len;
  err = js_get_value_string_utf8(env, value, nullptr, 0, &len);
  assert(err == 0);

  std::string result(len, '\0');

  err = js_get_value_string_utf8(env, value, reinterpret_cast<utf8_t *>(result.data()), len, nullptr);
  assert(err == 0);

  return result;
}

void
bare_qt__set(js_env_t *env, js_value_t *object, const char *name, js_value_t *value) {
  int err = js_set_named_property(env, object, name, value);
  assert(err == 0);
}

js_value_t *
bare_qt__number(js_env_t *env, double value) {
  js_value_t *result;
  int err = js_create_double(env, value, &result);
  assert(err == 0);

  return result;
}

void
bare_qt__on_handle_finalize(js_env_t *env, void *data, void *hint) {
  delete static_cast<QPointer<QObject> *>(data);
}

js_value_t *
bare_qt__wrap(bare_qt_t *addon, QObject *object) {
  int err;

  js_env_t *env = addon->env;

  js_value_t *result;

  if (object == nullptr) {
    err = js_get_null(env, &result);
    assert(err == 0);

    return result;
  }

  if (auto ref = addon->wrappers.value(object)) {
    err = js_get_reference_value(env, ref, &result);
    assert(err == 0);

    if (result) return result;

    err = js_delete_reference(env, ref);
    assert(err == 0);
  } else {
    QObject::connect(object, &QObject::destroyed, &addon->context, [addon, object]() {
      if (addon->detached) return;

      if (auto ref = addon->wrappers.take(object)) {
        int err = js_delete_reference(addon->env, ref);
        assert(err == 0);
      }
    });
  }

  js_value_t *handle;
  err = js_create_external(env, new QPointer<QObject>(object), bare_qt__on_handle_finalize, nullptr, &handle);
  assert(err == 0);

  js_value_t *constructor;
  err = js_get_reference_value(env, addon->constructor, &constructor);
  assert(err == 0);

  err = js_new_instance(env, constructor, 1, &handle, &result);
  assert(err == 0);

  js_ref_t *ref;
  err = js_create_reference(env, result, 0, &ref);
  assert(err == 0);

  addon->wrappers.insert(object, ref);

  return result;
}

js_value_t *
bare_qt__to_js(bare_qt_t *addon, const QVariant &value) {
  int err;

  js_env_t *env = addon->env;

  js_value_t *result;

  if (!value.isValid() || value.isNull()) {
    if (value.metaType().flags() & QMetaType::PointerToQObject) {
      err = js_get_null(env, &result);
    } else {
      err = js_get_undefined(env, &result);
    }
    assert(err == 0);

    return result;
  }

  QMetaType type = value.metaType();

  if (type == QMetaType::fromType<QJSValue>()) {
    return bare_qt__to_js(addon, value.value<QJSValue>().toVariant());
  }

  if (type.flags() & QMetaType::PointerToQObject) {
    return bare_qt__wrap(addon, value.value<QObject *>());
  }

  switch (type.id()) {
  case QMetaType::Bool:
    err = js_get_boolean(env, value.toBool(), &result);
    assert(err == 0);

    return result;

  case QMetaType::Int:
  case QMetaType::UInt:
  case QMetaType::Long:
  case QMetaType::ULong:
  case QMetaType::LongLong:
  case QMetaType::ULongLong:
  case QMetaType::Short:
  case QMetaType::UShort:
  case QMetaType::Char:
  case QMetaType::SChar:
  case QMetaType::UChar:
  case QMetaType::Float:
  case QMetaType::Double:
    return bare_qt__number(env, value.toDouble());

  case QMetaType::QString:
    return bare_qt__string(env, value.toString());

  case QMetaType::QUrl:
    return bare_qt__string(env, value.toUrl().toString());

  case QMetaType::QPointF:
  case QMetaType::QPoint: {
    QPointF point = value.toPointF();

    err = js_create_object(env, &result);
    assert(err == 0);

    bare_qt__set(env, result, "x", bare_qt__number(env, point.x()));
    bare_qt__set(env, result, "y", bare_qt__number(env, point.y()));

    return result;
  }

  case QMetaType::QSizeF:
  case QMetaType::QSize: {
    QSizeF size = value.toSizeF();

    err = js_create_object(env, &result);
    assert(err == 0);

    bare_qt__set(env, result, "width", bare_qt__number(env, size.width()));
    bare_qt__set(env, result, "height", bare_qt__number(env, size.height()));

    return result;
  }

  case QMetaType::QRectF:
  case QMetaType::QRect: {
    QRectF rect = value.toRectF();

    err = js_create_object(env, &result);
    assert(err == 0);

    bare_qt__set(env, result, "x", bare_qt__number(env, rect.x()));
    bare_qt__set(env, result, "y", bare_qt__number(env, rect.y()));
    bare_qt__set(env, result, "width", bare_qt__number(env, rect.width()));
    bare_qt__set(env, result, "height", bare_qt__number(env, rect.height()));

    return result;
  }

  case QMetaType::QVariantMap:
  case QMetaType::QVariantHash: {
    QVariantMap map = value.toMap();

    err = js_create_object(env, &result);
    assert(err == 0);

    for (auto it = map.cbegin(); it != map.cend(); it++) {
      err = js_set_property(env, result, bare_qt__string(env, it.key()), bare_qt__to_js(addon, it.value()));
      assert(err == 0);
    }

    return result;
  }
  }

  if (type.flags() & QMetaType::IsEnumeration) {
    return bare_qt__number(env, value.toLongLong());
  }

  if (value.canConvert<QVariantList>() && type.id() != QMetaType::QByteArray) {
    QVariantList list = value.toList();

    err = js_create_array_with_length(env, list.size(), &result);
    assert(err == 0);

    for (qsizetype i = 0; i < list.size(); i++) {
      err = js_set_element(env, result, i, bare_qt__to_js(addon, list[i]));
      assert(err == 0);
    }

    return result;
  }

  if (value.canConvert<QString>()) {
    return bare_qt__string(env, value.toString());
  }

  err = js_get_undefined(env, &result);
  assert(err == 0);

  return result;
}

QObject *
bare_qt__unwrap(bare_qt_t *addon, js_value_t *value) {
  int err;

  js_env_t *env = addon->env;

  js_value_t *constructor;
  err = js_get_reference_value(env, addon->constructor, &constructor);
  assert(err == 0);

  bool is_wrapper;
  err = js_instanceof(env, value, constructor, &is_wrapper);
  assert(err == 0);

  if (!is_wrapper) return nullptr;

  js_value_t *handle;
  err = js_get_named_property(env, value, "_handle", &handle);
  assert(err == 0);

  QPointer<QObject> *pointer;
  err = js_get_value_external(env, handle, reinterpret_cast<void **>(&pointer));
  assert(err == 0);

  return pointer->data();
}

QVariant
bare_qt__from_js(bare_qt_t *addon, js_value_t *value) {
  int err;

  js_env_t *env = addon->env;

  js_value_type_t type;
  err = js_typeof(env, value, &type);
  assert(err == 0);

  switch (type) {
  case js_boolean: {
    bool result;
    err = js_get_value_bool(env, value, &result);
    assert(err == 0);

    return QVariant(result);
  }

  case js_number: {
    double result;
    err = js_get_value_double(env, value, &result);
    assert(err == 0);

    return QVariant(result);
  }

  case js_string:
    return QVariant(bare_qt__qstring(env, value));

  case js_object: {
    bool is_array;
    err = js_is_array(env, value, &is_array);
    assert(err == 0);

    if (is_array) {
      uint32_t len;
      err = js_get_array_length(env, value, &len);
      assert(err == 0);

      QVariantList list;

      for (uint32_t i = 0; i < len; i++) {
        js_value_t *element;
        err = js_get_element(env, value, i, &element);
        assert(err == 0);

        list.append(bare_qt__from_js(addon, element));
      }

      return list;
    }

    if (QObject *object = bare_qt__unwrap(addon, value)) {
      return QVariant::fromValue(object);
    }

    js_value_t *keys;
    err = js_get_property_names(env, value, &keys);
    assert(err == 0);

    uint32_t len;
    err = js_get_array_length(env, keys, &len);
    assert(err == 0);

    QVariantMap map;

    for (uint32_t i = 0; i < len; i++) {
      js_value_t *key;
      err = js_get_element(env, keys, i, &key);
      assert(err == 0);

      js_value_t *property;
      err = js_get_property(env, value, key, &property);
      assert(err == 0);

      map.insert(bare_qt__qstring(env, key), bare_qt__from_js(addon, property));
    }

    return map;
  }

  default:
    return QVariant();
  }
}

bool
bare_qt__coerce(QObject *object, QVariant &value, QMetaType type) {
  if (type == QMetaType::fromType<QVariant>() || value.metaType() == type) return true;

  if (type == QMetaType::fromType<QJSValue>()) {
    QJSEngine *engine = qjsEngine(object);

    if (engine) {
      value = QVariant::fromValue(engine->toScriptValue(value));

      return true;
    }
  }

  if (!value.isValid()) {
    value = QVariant(type);

    return true;
  }

  return value.convert(type);
}

bare_qt_t *
bare_qt__addon(js_env_t *env, js_callback_info_t *info, size_t *argc, js_value_t **argv) {
  bare_qt_t *addon;
  int err = js_get_callback_info(env, info, argc, argv, nullptr, reinterpret_cast<void **>(&addon));
  assert(err == 0);

  return addon;
}

QObject *
bare_qt__object(js_env_t *env, js_value_t *handle) {
  QPointer<QObject> *pointer;
  int err = js_get_value_external(env, handle, reinterpret_cast<void **>(&pointer));
  assert(err == 0);

  QObject *object = pointer->data();

  if (object == nullptr) {
    err = js_throw_error(env, "OBJECT_DESTROYED", "Object has been destroyed");
    assert(err == 0);
  }

  return object;
}

QMetaMethod
bare_qt__method(QObject *object, const QByteArray &name, int argc, bool signal) {
  const QMetaObject *meta = object->metaObject();

  for (int i = meta->methodCount() - 1; i >= 0; i--) {
    QMetaMethod method = meta->method(i);

    if (method.name() != name) continue;

    if (signal) {
      if (method.methodType() == QMetaMethod::Signal) return method;
    } else if (method.parameterCount() == argc) {
      return method;
    }
  }

  return QMetaMethod();
}

// The objects an engine created go first, as they refer to the engine.
void
bare_qt__destroy_engine(QQmlEngine *engine, const QList<QPointer<QObject>> &objects) {
  for (auto &object : objects) delete object.data();

  delete engine;
}

void
bare_qt__on_teardown(void *data) {
  auto addon = static_cast<bare_qt_t *>(data);

  addon->detached = true;

  // A connection is a child of its sender, so the connections go before the
  // objects of the engines that would otherwise delete them.
  for (auto connection : addon->connections) delete connection;

  for (auto it = addon->engines.cbegin(); it != addon->engines.cend(); it++) {
    bare_qt__destroy_engine(it.key(), it.value());
  }

  delete addon;
}

js_value_t *
bare_qt_init(js_env_t *env, js_callback_info_t *info) {
  int err;

  size_t argc = 1;
  js_value_t *argv[1];

  auto addon = bare_qt__addon(env, info, &argc, argv);

  err = js_create_reference(env, argv[0], 1, &addon->constructor);
  assert(err == 0);

  return nullptr;
}

js_value_t *
bare_qt_engine_create(js_env_t *env, js_callback_info_t *info) {
  int err;

  auto addon = bare_qt__addon(env, info, nullptr, nullptr);

  auto engine = new QQmlEngine();

  addon->engines.insert(engine, {});

  QObject::connect(engine, &QQmlEngine::quit, QCoreApplication::instance(), &QCoreApplication::quit, Qt::QueuedConnection);

  return bare_qt__wrap(addon, engine);
}

js_value_t *
bare_qt_engine_load(js_env_t *env, js_callback_info_t *info) {
  int err;

  size_t argc = 3;
  js_value_t *argv[3];

  auto addon = bare_qt__addon(env, info, &argc, argv);

  auto engine = qobject_cast<QQmlEngine *>(bare_qt__object(env, argv[0]));

  if (engine == nullptr) return nullptr;

  QQmlComponent component(engine);

  component.setData(bare_qt__qstring(env, argv[1]).toUtf8(), QUrl(bare_qt__qstring(env, argv[2])));

  if (component.isError()) {
    err = js_throw_error(env, "QML_ERROR", component.errorString().toUtf8().constData());
    assert(err == 0);

    return nullptr;
  }

  QObject *object = component.create();

  if (object == nullptr) {
    err = js_throw_error(env, "QML_ERROR", component.errorString().toUtf8().constData());
    assert(err == 0);

    return nullptr;
  }

  // The engine owns what it creates, so that the objects go away with it and
  // no wrapper being collected takes a window down with it.
  QQmlEngine::setObjectOwnership(object, QQmlEngine::CppOwnership);

  addon->engines[engine].append(object);

  return bare_qt__wrap(addon, object);
}

js_value_t *
bare_qt_engine_destroy(js_env_t *env, js_callback_info_t *info) {
  size_t argc = 1;
  js_value_t *argv[1];

  auto addon = bare_qt__addon(env, info, &argc, argv);

  auto engine = qobject_cast<QQmlEngine *>(bare_qt__object(env, argv[0]));

  if (engine == nullptr) return nullptr;

  bare_qt__destroy_engine(engine, addon->engines.take(engine));

  return nullptr;
}

js_value_t *
bare_qt_object_class_name(js_env_t *env, js_callback_info_t *info) {
  size_t argc = 1;
  js_value_t *argv[1];

  bare_qt__addon(env, info, &argc, argv);

  QObject *object = bare_qt__object(env, argv[0]);

  if (object == nullptr) return nullptr;

  return bare_qt__string(env, QString::fromUtf8(object->metaObject()->className()));
}

js_value_t *
bare_qt_object_find(js_env_t *env, js_callback_info_t *info) {
  size_t argc = 2;
  js_value_t *argv[2];

  auto addon = bare_qt__addon(env, info, &argc, argv);

  QObject *object = bare_qt__object(env, argv[0]);

  if (object == nullptr) return nullptr;

  return bare_qt__wrap(addon, object->findChild<QObject *>(bare_qt__qstring(env, argv[1])));
}

js_value_t *
bare_qt_object_get(js_env_t *env, js_callback_info_t *info) {
  int err;

  size_t argc = 2;
  js_value_t *argv[2];

  auto addon = bare_qt__addon(env, info, &argc, argv);

  QObject *object = bare_qt__object(env, argv[0]);

  if (object == nullptr) return nullptr;

  auto name = bare_qt__utf8(env, argv[1]);

  int index = object->metaObject()->indexOfProperty(name.c_str());

  if (index < 0) {
    err = js_throw_errorf(env, "UNKNOWN_PROPERTY", "%s has no property '%s'", object->metaObject()->className(), name.c_str());
    assert(err == 0);

    return nullptr;
  }

  return bare_qt__to_js(addon, object->metaObject()->property(index).read(object));
}

js_value_t *
bare_qt_object_set(js_env_t *env, js_callback_info_t *info) {
  int err;

  size_t argc = 3;
  js_value_t *argv[3];

  auto addon = bare_qt__addon(env, info, &argc, argv);

  QObject *object = bare_qt__object(env, argv[0]);

  if (object == nullptr) return nullptr;

  auto name = bare_qt__utf8(env, argv[1]);

  int index = object->metaObject()->indexOfProperty(name.c_str());

  if (index < 0) {
    err = js_throw_errorf(env, "UNKNOWN_PROPERTY", "%s has no property '%s'", object->metaObject()->className(), name.c_str());
    assert(err == 0);

    return nullptr;
  }

  QMetaProperty property = object->metaObject()->property(index);

  QVariant value = bare_qt__from_js(addon, argv[2]);

  if (!bare_qt__coerce(object, value, property.metaType()) || !property.write(object, value)) {
    err = js_throw_errorf(env, "INVALID_PROPERTY_VALUE", "Could not write property '%s' of %s", name.c_str(), object->metaObject()->className());
    assert(err == 0);
  }

  return nullptr;
}

js_value_t *
bare_qt_object_invoke(js_env_t *env, js_callback_info_t *info) {
  int err;

  size_t argc = 3;
  js_value_t *argv[3];

  auto addon = bare_qt__addon(env, info, &argc, argv);

  QObject *object = bare_qt__object(env, argv[0]);

  if (object == nullptr) return nullptr;

  auto name = bare_qt__utf8(env, argv[1]);

  uint32_t len;
  err = js_get_array_length(env, argv[2], &len);
  assert(err == 0);

  QMetaMethod method = bare_qt__method(object, QByteArray::fromStdString(name), len, false);

  if (!method.isValid()) {
    err = js_throw_errorf(env, "UNKNOWN_METHOD", "%s has no method '%s' taking %u arguments", object->metaObject()->className(), name.c_str(), len);
    assert(err == 0);

    return nullptr;
  }

  std::vector<QVariant> args(len);
  std::vector<void *> pointers(len + 1);

  for (uint32_t i = 0; i < len; i++) {
    js_value_t *arg;
    err = js_get_element(env, argv[2], i, &arg);
    assert(err == 0);

    QMetaType type = method.parameterMetaType(i);

    args[i] = bare_qt__from_js(addon, arg);

    if (!bare_qt__coerce(object, args[i], type)) {
      err = js_throw_errorf(env, "INVALID_ARGUMENT", "Argument %u of method '%s' of %s has the wrong type", i, name.c_str(), object->metaObject()->className());
      assert(err == 0);

      return nullptr;
    }

    pointers[i + 1] = type == QMetaType::fromType<QVariant>() ? &args[i] : args[i].data();
  }

  QMetaType type = method.returnMetaType();

  QVariant result;

  if (type == QMetaType::fromType<QVariant>()) {
    pointers[0] = &result;
  } else if (type.isValid() && type.id() != QMetaType::Void) {
    result = QVariant(type);
    pointers[0] = result.data();
  } else {
    pointers[0] = nullptr;
  }

  QMetaObject::metacall(object, QMetaObject::InvokeMetaMethod, method.methodIndex(), pointers.data());

  return bare_qt__to_js(addon, result);
}

js_value_t *
bare_qt_object_connect(js_env_t *env, js_callback_info_t *info) {
  int err;

  size_t argc = 3;
  js_value_t *argv[3];

  auto addon = bare_qt__addon(env, info, &argc, argv);

  QObject *object = bare_qt__object(env, argv[0]);

  if (object == nullptr) return nullptr;

  auto name = bare_qt__utf8(env, argv[1]);

  QMetaMethod signal = bare_qt__method(object, QByteArray::fromStdString(name), 0, true);

  if (!signal.isValid()) {
    err = js_throw_errorf(env, "UNKNOWN_SIGNAL", "%s has no signal '%s'", object->metaObject()->className(), name.c_str());
    assert(err == 0);

    return nullptr;
  }

  js_ref_t *callback;
  err = js_create_reference(env, argv[2], 1, &callback);
  assert(err == 0);

  auto connection = new bare_qt_connection_t(addon, object, signal, callback);

  js_value_t *handle;
  err = js_create_external(env, new QPointer<QObject>(connection), bare_qt__on_handle_finalize, nullptr, &handle);
  assert(err == 0);

  return handle;
}

js_value_t *
bare_qt_object_disconnect(js_env_t *env, js_callback_info_t *info) {
  int err;

  size_t argc = 1;
  js_value_t *argv[1];

  bare_qt__addon(env, info, &argc, argv);

  QPointer<QObject> *pointer;
  err = js_get_value_external(env, argv[0], reinterpret_cast<void **>(&pointer));
  assert(err == 0);

  delete pointer->data();

  return nullptr;
}

js_value_t *
bare_qt_application_get_quit_on_last_window_closed(js_env_t *env, js_callback_info_t *info) {
  js_value_t *result;
  int err = js_get_boolean(env, QGuiApplication::quitOnLastWindowClosed(), &result);
  assert(err == 0);

  return result;
}

js_value_t *
bare_qt_application_set_quit_on_last_window_closed(js_env_t *env, js_callback_info_t *info) {
  int err;

  size_t argc = 1;
  js_value_t *argv[1];

  bare_qt__addon(env, info, &argc, argv);

  bool value;
  err = js_get_value_bool(env, argv[0], &value);
  assert(err == 0);

  QGuiApplication::setQuitOnLastWindowClosed(value);

  return nullptr;
}

js_value_t *
bare_qt_application_quit(js_env_t *env, js_callback_info_t *info) {
  QCoreApplication::quit();

  return nullptr;
}

} // namespace

static js_value_t *
bare_qt_exports(js_env_t *env, js_value_t *exports) {
  int err;

  auto addon = new bare_qt_t();

  addon->env = env;

  err = js_add_teardown_callback(env, bare_qt__on_teardown, addon);
  assert(err == 0);

#define V(name, fn) \
  { \
    js_value_t *val; \
    err = js_create_function(env, name, -1, fn, addon, &val); \
    assert(err == 0); \
    err = js_set_named_property(env, exports, name, val); \
    assert(err == 0); \
  }

  V("init", bare_qt_init)
  V("engineCreate", bare_qt_engine_create)
  V("engineLoad", bare_qt_engine_load)
  V("engineDestroy", bare_qt_engine_destroy)
  V("objectClassName", bare_qt_object_class_name)
  V("objectFind", bare_qt_object_find)
  V("objectGet", bare_qt_object_get)
  V("objectSet", bare_qt_object_set)
  V("objectInvoke", bare_qt_object_invoke)
  V("objectConnect", bare_qt_object_connect)
  V("objectDisconnect", bare_qt_object_disconnect)
  V("applicationGetQuitOnLastWindowClosed", bare_qt_application_get_quit_on_last_window_closed)
  V("applicationSetQuitOnLastWindowClosed", bare_qt_application_set_quit_on_last_window_closed)
  V("applicationQuit", bare_qt_application_quit)
#undef V

  return exports;
}

BARE_MODULE(bare_qt, bare_qt_exports)
