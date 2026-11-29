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
    static Object pick(int k) {
        if (k == 0) {
            return 7;
        }
        if (k == 1) {
            return "seven";
        }
        return new Point(k, 4);
    }

    static String describe(Object v) {
        if (v instanceof Integer) {
            return "int " + ((Integer) v * 3);
        }
        if (v instanceof String) {
            return "str " + v + "!";
        }
        return "point " + ((Point) v).sum();
    }

    public static void run() {
        for (int k = 0; k < 4; k++) {
            System.out.println(describe(pick(k)));
        }
    }
}
