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
    static String show(Object v) {
        if (v == null) {
            return "nothing";
        }
        if (v instanceof Point) {
            return "point " + ((Point) v).sum();
        }
        return "number " + ((Integer) v - 1);
    }

    public static void run() {
        Object slot = null;
        System.out.println(show(slot));
        slot = 10;
        System.out.println(show(slot));
        slot = new Point(3, 3);
        System.out.println(show(slot));
        slot = null;
        System.out.println(show(slot));
    }
}
