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
    static String combine(Object a, Object b) {
        if (a instanceof Integer) {
            if (b instanceof Integer) {
                return "nn " + ((Integer) a + (Integer) b);
            }
            if (b instanceof Point) {
                return "np " + ((Integer) a * ((Point) b).sum());
            }
            return "ns " + ((Integer) a * 2) + b;
        } else {
            if (b instanceof Point) {
                return "sp " + a + ((Point) b).sum();
            }
            return "ss " + a + b;
        }
    }

    public static void run() {
        System.out.println(combine(1, 2));
        System.out.println(combine(3, "x"));
        System.out.println(combine("t", new Point(1, 6)));
        System.out.println(combine("t", "u"));
        System.out.println(combine(4, new Point(2, 3)));
        System.out.println(combine(4, "").equals("ns 8") ? "match" : "differs");
    }
}
