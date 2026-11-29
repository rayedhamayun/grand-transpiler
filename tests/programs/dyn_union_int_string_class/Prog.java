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
    static String describe(Object v) {
        if (v instanceof Point) {
            return "point " + ((Point) v).sum();
        } else if (v instanceof Integer) {
            return "number " + ((Integer) v * 2);
        } else {
            return "text " + v;
        }
    }

    public static void run() {
        Object slot = 4;
        System.out.println(describe(slot));
        slot = "hi";
        System.out.println(describe(slot));
        slot = new Point(2, 3);
        System.out.println(describe(slot));
    }
}
