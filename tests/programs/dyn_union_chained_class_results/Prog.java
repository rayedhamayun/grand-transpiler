class Square {
    int side;

    Square(int side) {
        this.side = side;
    }

    Square scale(int k) {
        return new Square(side * k);
    }

    int area() {
        return side * side;
    }
}

class Rect {
    int w;
    int h;

    Rect(int w, int h) {
        this.w = w;
        this.h = h;
    }

    Rect scale(int k) {
        return new Rect(w * k, h * k);
    }

    int area() {
        return w * h;
    }
}

public class Prog {
    static int grown(Object shape) {
        if (shape instanceof Square) {
            return ((Square) shape).scale(2).area();
        }
        return ((Rect) shape).scale(2).area();
    }

    public static void run() {
        Object s = new Square(3);
        System.out.println(grown(s));
        s = new Rect(1, 2);
        System.out.println(grown(s));
        System.out.println(grown(new Square(1)) + grown(new Rect(2, 5)));
    }
}
