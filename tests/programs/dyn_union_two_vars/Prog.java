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
        if (a instanceof Integer && b instanceof Integer) {
            return "sum " + ((Integer) a + (Integer) b);
        }
        if (a instanceof Point && b instanceof Integer) {
            return "shifted " + (((Point) a).sum() + (Integer) b);
        }
        return "mixed";
    }

    public static void run() {
        System.out.println(combine(2, 3));
        System.out.println(combine(new Point(1, 1), 10));
        System.out.println(combine("x", new Point(0, 0)));
    }
}
