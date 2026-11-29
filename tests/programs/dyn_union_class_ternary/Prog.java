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
    public static void run() {
        for (int i = 0; i < 3; i++) {
            Object v = i == 1 ? new Point(i, 10) : i * 7;
            if (v instanceof Point) {
                System.out.println("point " + ((Point) v).sum());
            } else {
                System.out.println("number " + v);
            }
        }
    }
}
