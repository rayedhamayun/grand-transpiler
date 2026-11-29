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

class Cell {
    Object value = 0;

    void setText(String t) {
        value = t;
    }

    void setNumber(int n) {
        value = n;
    }

    void setPoint(int x, int y) {
        value = new Point(x, y);
    }

    String show() {
        if (value instanceof Integer) {
            return "number " + ((Integer) value + 1);
        }
        if (value instanceof Point) {
            return "point " + ((Point) value).sum();
        }
        return "text " + value;
    }
}

public class Prog {
    public static void run() {
        Cell c = new Cell();
        System.out.println(c.show());
        c.setText("abc");
        System.out.println(c.show());
        c.setNumber(41);
        System.out.println(c.show());
        c.setPoint(2, 5);
        System.out.println(c.show());
    }
}
