class JPair {
    String key;
    Object value;
    JPair next;

    JPair(String key, Object value, JPair next) {
        this.key = key;
        this.value = value;
        this.next = next;
    }
}

class JObject {
    JPair first = null;
    int size = 0;

    JObject set(String key, Object value) {
        for (JPair p = first; p != null; p = p.next) {
            if (p.key.equals(key)) {
                p.value = value;
                return this;
            }
        }
        first = new JPair(key, value, first);
        size++;
        return this;
    }

    Object get(String key) {
        for (JPair p = first; p != null; p = p.next) {
            if (p.key.equals(key)) {
                return p.value;
            }
        }
        return null;
    }
}

class Cell {
    Object value;
    Cell next = null;

    Cell(Object value) {
        this.value = value;
    }
}

class JList {
    Cell head = null;
    Cell tail = null;
    int length = 0;

    JList push(Object value) {
        Cell cell = new Cell(value);
        if (tail == null) {
            head = cell;
        } else {
            tail.next = cell;
        }
        tail = cell;
        length++;
        return this;
    }
}

public class Prog {
    static String serialize(Object v) {
        if (v == null) {
            return "null";
        }
        if (v instanceof Integer) {
            return "" + v;
        }
        if (v instanceof String) {
            return "\"" + v + "\"";
        }
        if (v instanceof JList) {
            String out = "[";
            for (Cell c = ((JList) v).head; c != null; c = c.next) {
                out = out + serialize(c.value) + (c.next != null ? "," : "");
            }
            return out + "]";
        }
        String out = "{";
        for (JPair p = ((JObject) v).first; p != null; p = p.next) {
            out = out + "\"" + p.key + "\":" + serialize(p.value) + (p.next != null ? "," : "");
        }
        return out + "}";
    }

    static int sumNumbers(Object v) {
        if (v instanceof Integer) {
            return (Integer) v;
        }
        int total = 0;
        if (v instanceof JList) {
            for (Cell c = ((JList) v).head; c != null; c = c.next) {
                total += sumNumbers(c.value);
            }
        } else if (v instanceof JObject) {
            for (JPair p = ((JObject) v).first; p != null; p = p.next) {
                total += sumNumbers(p.value);
            }
        }
        return total;
    }

    static int depth(Object v) {
        int best = 0;
        if (v instanceof JList) {
            for (Cell c = ((JList) v).head; c != null; c = c.next) {
                int d = depth(c.value);
                if (d > best) {
                    best = d;
                }
            }
            return best + 1;
        }
        if (v instanceof JObject) {
            for (JPair p = ((JObject) v).first; p != null; p = p.next) {
                int d = depth(p.value);
                if (d > best) {
                    best = d;
                }
            }
            return best + 1;
        }
        return 0;
    }

    public static void run() {
        JList scores = new JList().push(90).push(72).push(85);
        JObject user = new JObject().set("name", "ada").set("age", 36).set("scores", scores);
        JObject doc = new JObject().set("version", 2).set("user", user).set("tags", new JList().push("x").push("y")).set("extra", null);
        System.out.println(serialize(doc));
        System.out.println(sumNumbers(doc) + " " + depth(doc));
        user.set("age", 37);
        scores.push(100);
        System.out.println(serialize(doc.get("user")));
        System.out.println(sumNumbers(doc.get("user")) + " " + ((JList) user.get("scores")).length);
        Object missing = doc.get("nope");
        System.out.println(missing == null ? "missing" : "found");
        System.out.println(serialize(doc.get("tags")) + " " + doc.size + " " + user.size);
    }
}
