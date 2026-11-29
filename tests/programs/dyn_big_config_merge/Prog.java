class Setting {
    String key;
    Object value;
    Setting next = null;

    Setting(String key, Object value) {
        this.key = key;
        this.value = value;
    }
}

class Section {
    Setting first = null;
    int count = 0;

    Setting find(String key) {
        for (Setting s = first; s != null; s = s.next) {
            if (s.key.equals(key)) {
                return s;
            }
        }
        return null;
    }

    Section put(String key, Object value) {
        Setting found = find(key);
        if (found != null) {
            found.value = value;
            return this;
        }
        Setting setting = new Setting(key, value);
        if (first == null) {
            first = setting;
        } else {
            Setting last = first;
            while (last.next != null) {
                last = last.next;
            }
            last.next = setting;
        }
        count++;
        return this;
    }
}

class Path {
    String key;
    Path next;

    Path(String key, Path next) {
        this.key = key;
        this.next = next;
    }
}

public class Prog {
    static Object lookup(Object v, Path path) {
        if (path == null) {
            return v;
        }
        if (!(v instanceof Section)) {
            return null;
        }
        Setting found = ((Section) v).find(path.key);
        if (found == null) {
            return null;
        }
        return lookup(found.value, path.next);
    }

    static Object getOr(Object v, Path path, Object fallback) {
        Object found = lookup(v, path);
        return found == null ? fallback : found;
    }

    static Section merge(Section base, Section over) {
        Section result = new Section();
        for (Setting s = base.first; s != null; s = s.next) {
            result.put(s.key, s.value);
        }
        for (Setting o = over.first; o != null; o = o.next) {
            Setting existing = result.find(o.key);
            if (existing != null && existing.value instanceof Section && o.value instanceof Section) {
                existing.value = merge((Section) existing.value, (Section) o.value);
            } else {
                result.put(o.key, o.value);
            }
        }
        return result;
    }

    static int dump(Section section, String indent) {
        int lines = 0;
        for (Setting s = section.first; s != null; s = s.next) {
            if (s.value instanceof Section) {
                System.out.println(indent + s.key + ":");
                lines += 1 + dump((Section) s.value, indent + "  ");
            } else {
                System.out.println(indent + s.key + " = " + s.value);
                lines++;
            }
        }
        return lines;
    }

    static String show(Object v) {
        return v instanceof Section ? "[section]" : "" + v;
    }

    static Path path2(String a, String b) {
        return new Path(a, new Path(b, null));
    }

    public static void run() {
        Section base = new Section().put("name", "app").put("server", new Section().put("host", "localhost").put("port", 80)).put("debug", 0);
        Section over = new Section().put("server", new Section().put("port", 8080).put("tls", "on")).put("debug", 1).put("extra", new Section().put("mode", "fast"));
        Section merged = merge(base, over);
        System.out.println(dump(merged, "") + " lines");
        System.out.println((Integer) getOr(merged, path2("server", "port"), -1) + 1);
        System.out.println(show(getOr(merged, path2("server", "missing"), "n/a")));
        System.out.println((Integer) getOr(merged, new Path("debug", null), 0) + 10);
        System.out.println(show(getOr(merged, path2("name", "x"), "not a section")));
        System.out.println(show(getOr(base, path2("server", "port"), -1)) + " " + merged.count + " " + base.count);
    }
}
