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
        if (v == null) {
            return "nothing";
        }
        if (v instanceof Integer) {
            return "number " + ((Integer) v - 1);
        }
        if (v instanceof Point) {
            return "point at " + ((Point) v).x + "," + ((Point) v).y;
        }
        return "text " + v;
    }

    public static void run() {
        Object slot = null;
        System.out.println(describe(slot));
        slot = 10;
        System.out.println(describe(slot));
        slot = new Point(3, 4);
        System.out.println(describe(slot));
        slot = "end";
        System.out.println(describe(slot));
        slot = null;
        System.out.println(describe(slot) + "!");
    }
}
