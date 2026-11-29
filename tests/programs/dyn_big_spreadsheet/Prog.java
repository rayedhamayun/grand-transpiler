abstract class Formula {
}

class SumOf extends Formula {
    String a;
    String b;

    SumOf(String a, String b) {
        this.a = a;
        this.b = b;
    }
}

class Product extends Formula {
    String a;
    String b;

    Product(String a, String b) {
        this.a = a;
        this.b = b;
    }
}

class Join extends Formula {
    String a;
    String b;
    String sep;

    Join(String a, String b, String sep) {
        this.a = a;
        this.b = b;
        this.sep = sep;
    }
}

class Cell {
    String name;
    Object content;
    Cell next;

    Cell(String name, Object content, Cell next) {
        this.name = name;
        this.content = content;
        this.next = next;
    }
}

class Sheet {
    Cell first = null;
    int evaluations = 0;

    Cell find(String name) {
        for (Cell c = first; c != null; c = c.next) {
            if (c.name.equals(name)) {
                return c;
            }
        }
        return null;
    }

    void set(String name, Object content) {
        Cell c = find(name);
        if (c != null) {
            c.content = content;
        } else {
            first = new Cell(name, content, first);
        }
    }

    Object value(String name) {
        Cell c = find(name);
        if (c == null) {
            return 0;
        }
        evaluations++;
        Object v = c.content;
        if (v instanceof SumOf) {
            Object a = value(((SumOf) v).a);
            Object b = value(((SumOf) v).b);
            if (a instanceof Integer && b instanceof Integer) {
                return (Integer) a + (Integer) b;
            }
            return "" + a + b;
        }
        if (v instanceof Product) {
            return (Integer) value(((Product) v).a) * (Integer) value(((Product) v).b);
        }
        if (v instanceof Join) {
            Join j = (Join) v;
            return "" + value(j.a) + j.sep + value(j.b);
        }
        return v;
    }

    String show(String name) {
        Object v = value(name);
        return name + "=" + (v instanceof Integer ? "#" + v : "'" + v + "'");
    }

    int formulas() {
        int n = 0;
        for (Cell c = first; c != null; c = c.next) {
            if (c.content instanceof Formula) {
                n++;
            }
        }
        return n;
    }
}

public class Prog {
    public static void run() {
        Sheet s = new Sheet();
        s.set("a", 4);
        s.set("b", 5);
        s.set("c", new SumOf("a", "b"));
        s.set("d", new Product("c", "c"));
        s.set("title", "total");
        s.set("e", new Join("title", "d", ": "));
        s.set("f", new SumOf("title", "a"));
        System.out.println(s.show("a") + " " + s.show("b") + " " + s.show("c"));
        System.out.println(s.show("d") + " " + s.show("e") + " " + s.show("f"));
        System.out.println(s.show("missing") + " " + s.formulas() + " " + s.evaluations);
        s.set("a", 10);
        System.out.println(s.show("c") + " " + s.show("d") + " " + s.show("e"));
        s.set("b", "x");
        s.set("d", 7);
        System.out.println(s.show("c") + " " + s.show("e") + " " + s.formulas());
    }
}
