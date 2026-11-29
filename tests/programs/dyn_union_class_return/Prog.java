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
    static Object make(int kind) {
        if (kind == 0) {
            return new Point(1, 2);
        }
        if (kind == 1) {
            return "label";
        }
        return kind * 100;
    }

    public static void run() {
        for (int k = 0; k < 3; k++) {
            Object made = make(k);
            if (made instanceof Point) {
                System.out.println("point at " + ((Point) made).x + "," + ((Point) made).y);
            } else if (made instanceof String) {
                System.out.println("string " + made);
            } else {
                System.out.println("number " + ((Integer) made + 1));
            }
        }
    }
}
