class Point {
    int x;
    int y;

    Point(int x, int y) {
        this.x = x;
        this.y = y;
    }

    int sum() {
        return x + y;
    }
}

public class Prog {
    static Object keep(Object v) {
        return v;
    }

    static Object relay(Object v) {
        return keep(keep(v));
    }

    public static void run() {
        Object a = relay(new Point(2, 2));
        Object b = relay(12);
        System.out.println(a instanceof Point ? "point " + ((Point) a).sum() : "other");
        System.out.println(b instanceof Integer ? "number " + ((Integer) b + 1) : "other");
    }
}
