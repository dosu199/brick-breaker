const Assets = {
  images: {} as Record<string, HTMLImageElement>,

  load(paths: readonly (string | undefined)[]): void {
    for (const path of paths) {
      if (!path || this.images[path]) continue;
      const image = new Image();
      image.src = path;
      this.images[path] = image;
    }
  },

  get(path: string): HTMLImageElement | null {
    const image = this.images[path];
    return image?.complete && image.naturalWidth > 0 ? image : null;
  },
};
