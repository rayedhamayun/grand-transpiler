class Acc {
    Object total;

    Acc(Object start) {
        total = start;
    }

    Acc add(Object x) {
        if (total instanceof Integer && x instanceof Integer) {
            total = (Integer) total + (Integer) x;
        } else {
            total = "" + total + x;
        }
        return this;
    }
}

public class Prog {
    public static void run() {
        Acc a = new Acc(0);
        a.add(5).add(7);
        Acc b = new Acc("");
        b.add("x").add(3).add("y");
        System.out.println(a.total);
        System.out.println(b.total);
        System.out.println(new Acc(a.total).add(b.total).total);
    }
}
