abstract class Expr {
}

class Num extends Expr {
    int value;

    Num(int value) {
        this.value = value;
    }
}

class Str extends Expr {
    String text;

    Str(String text) {
        this.text = text;
    }
}

class Add extends Expr {
    Expr left;
    Expr right;

    Add(Expr left, Expr right) {
        this.left = left;
        this.right = right;
    }
}

class Mul extends Expr {
    Expr left;
    Expr right;

    Mul(Expr left, Expr right) {
        this.left = left;
        this.right = right;
    }
}

class Neg extends Expr {
    Expr inner;

    Neg(Expr inner) {
        this.inner = inner;
    }
}

class Ref extends Expr {
    String name;

    Ref(String name) {
        this.name = name;
    }
}

class Let extends Expr {
    String name;
    Expr value;
    Expr body;

    Let(String name, Expr value, Expr body) {
        this.name = name;
        this.value = value;
        this.body = body;
    }
}

class Binding {
    String name;
    Object value;
    Binding next;

    Binding(String name, Object value, Binding next) {
        this.name = name;
        this.value = value;
        this.next = next;
    }
}

public class Prog {
    static Object lookup(Binding env, String name) {
        for (Binding b = env; b != null; b = b.next) {
            if (b.name.equals(name)) {
                return b.value;
            }
        }
        return 0;
    }

    static Object evaluate(Expr e, Binding env) {
        if (e instanceof Num) {
            return ((Num) e).value;
        }
        if (e instanceof Str) {
            return ((Str) e).text;
        }
        if (e instanceof Add) {
            Object l = evaluate(((Add) e).left, env);
            Object r = evaluate(((Add) e).right, env);
            if (l instanceof Integer && r instanceof Integer) {
                return (Integer) l + (Integer) r;
            }
            return "" + l + r;
        }
        if (e instanceof Mul) {
            return (Integer) evaluate(((Mul) e).left, env) * (Integer) evaluate(((Mul) e).right, env);
        }
        if (e instanceof Neg) {
            return -(Integer) evaluate(((Neg) e).inner, env);
        }
        if (e instanceof Ref) {
            return lookup(env, ((Ref) e).name);
        }
        Let let = (Let) e;
        return evaluate(let.body, new Binding(let.name, evaluate(let.value, env), env));
    }

    static String show(Expr e) {
        if (e instanceof Num) {
            return "" + ((Num) e).value;
        }
        if (e instanceof Str) {
            return "'" + ((Str) e).text + "'";
        }
        if (e instanceof Add) {
            return "(" + show(((Add) e).left) + " + " + show(((Add) e).right) + ")";
        }
        if (e instanceof Mul) {
            return show(((Mul) e).left) + " * " + show(((Mul) e).right);
        }
        if (e instanceof Neg) {
            return "-" + show(((Neg) e).inner);
        }
        if (e instanceof Ref) {
            return ((Ref) e).name;
        }
        Let let = (Let) e;
        return "let " + let.name + " = " + show(let.value) + " in " + show(let.body);
    }

    static int size(Expr e) {
        if (e instanceof Add) {
            return 1 + size(((Add) e).left) + size(((Add) e).right);
        }
        if (e instanceof Mul) {
            return 1 + size(((Mul) e).left) + size(((Mul) e).right);
        }
        if (e instanceof Neg) {
            return 1 + size(((Neg) e).inner);
        }
        if (e instanceof Let) {
            return 1 + size(((Let) e).value) + size(((Let) e).body);
        }
        return 1;
    }

    static void report(Expr e) {
        System.out.println(show(e) + " => " + evaluate(e, null) + " [" + size(e) + " nodes]");
    }

    public static void run() {
        report(new Let("x", new Num(6), new Add(new Mul(new Ref("x"), new Num(7)), new Neg(new Ref("x")))));
        report(new Add(new Str("n="), new Let("y", new Num(2), new Mul(new Ref("y"), new Ref("y")))));
        report(new Add(new Add(new Num(1), new Num(2)), new Str("!")));
        report(new Let("a", new Str("hi"), new Add(new Ref("a"), new Ref("a"))));
        report(new Let("x", new Num(1), new Let("x", new Add(new Ref("x"), new Num(10)), new Mul(new Ref("x"), new Ref("x")))));
        report(new Add(new Ref("unbound"), new Num(5)));
    }
}
