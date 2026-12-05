import { defineConfig } from 'vitepress'

function createReferenceSidebar(prefix, labels) {
  return [
    {
      text: labels.runtime,
      collapsed: false,
      items: [
        { text: 'JSRuntime', link: `${prefix}/reference/JSRuntime` },
        { text: 'JSContext', link: `${prefix}/reference/JSContext` },
        { text: 'JSError', link: `${prefix}/reference/JSError` }
      ]
    },
    {
      text: labels.proxies,
      collapsed: false,
      items: [
        { text: 'JSObject', link: `${prefix}/reference/JSObject` },
        { text: 'JSFunction', link: `${prefix}/reference/JSFunction` },
        { text: 'JSPromise', link: `${prefix}/reference/JSPromise` },
        { text: 'JSClassBuilder', link: `${prefix}/reference/JSClassBuilder` },
        { text: 'GodotValue', link: `${prefix}/reference/GodotValue` }
      ]
    },
    {
      text: labels.modules,
      collapsed: false,
      items: [
        { text: 'JSModuleLoader', link: `${prefix}/reference/JSModuleLoader` },
        { text: 'JSResourceModuleLoader', link: `${prefix}/reference/JSResourceModuleLoader` },
        { text: 'JSMemoryModuleLoader', link: `${prefix}/reference/JSMemoryModuleLoader` },
        { text: 'JSBytecodeOptions', link: `${prefix}/reference/JSBytecodeOptions` },
        { text: 'JSScriptResource', link: `${prefix}/reference/JSScriptResource` },
        { text: 'JSResourceFormatLoader', link: `${prefix}/reference/JSResourceFormatLoader` },
        { text: 'JSResourceFormatSaver', link: `${prefix}/reference/JSResourceFormatSaver` }
      ]
    },
    {
      text: labels.math,
      collapsed: true,
      items: [
        { text: 'Vector2', link: `${prefix}/reference/Vector2` },
        { text: 'Vector2i', link: `${prefix}/reference/Vector2i` },
        { text: 'Vector3', link: `${prefix}/reference/Vector3` },
        { text: 'Vector3i', link: `${prefix}/reference/Vector3i` },
        { text: 'Vector4', link: `${prefix}/reference/Vector4` },
        { text: 'Vector4i', link: `${prefix}/reference/Vector4i` },
        { text: 'Color', link: `${prefix}/reference/Color` },
        { text: 'Rect2', link: `${prefix}/reference/Rect2` },
        { text: 'Rect2i', link: `${prefix}/reference/Rect2i` },
        { text: 'Quaternion', link: `${prefix}/reference/Quaternion` },
        { text: 'Basis', link: `${prefix}/reference/Basis` },
        { text: 'Transform2D', link: `${prefix}/reference/Transform2D` },
        { text: 'Transform3D', link: `${prefix}/reference/Transform3D` },
        { text: 'Plane', link: `${prefix}/reference/Plane` },
        { text: 'AABB', link: `${prefix}/reference/AABB` }
      ]
    }
  ]
}

const zhGuide = [
  { text: '快速开始', link: '/guide/quick-start' },
  { text: 'Godot 对象', link: '/guide/objects' },
  { text: '类型转换', link: '/guide/types' }
]

const enGuide = [
  { text: 'Quick Start', link: '/en/guide/quick-start' },
  { text: 'Godot Objects', link: '/en/guide/objects' },
  { text: 'Type Conversion', link: '/en/guide/types' }
]

const zhReference = createReferenceSidebar('', {
  runtime: '运行时',
  proxies: '代理与类',
  modules: '模块与资源',
  math: '数学类型'
})

const enReference = createReferenceSidebar('/en', {
  runtime: 'Runtime',
  proxies: 'Proxies & Classes',
  modules: 'Modules & Resources',
  math: 'Math Types'
})

export default defineConfig({
  title: 'Godot JS API',
  base: process.env.DOCS_BASE_PATH ? `${process.env.DOCS_BASE_PATH.replace(/\/$/, '')}/` : '/',
  rewrites: {
    'zh/:rest*': ':rest*'
  },
  locales: {
    root: {
      label: '简体中文',
      lang: 'zh-CN',
      description: 'Godot JavaScript GDExtension 使用指南与类参考',
      themeConfig: {
        nav: [
          { text: '指南', link: '/guide/quick-start' },
          { text: '类参考', link: '/reference/' }
        ],
        sidebar: [{ text: '指南', items: zhGuide }, ...zhReference],
        outline: { level: [2, 3], label: '本页目录' },
        docFooter: { prev: '上一页', next: '下一页' },
        sidebarMenuLabel: '目录',
        darkModeSwitchLabel: '外观',
        returnToTopLabel: '返回顶部',
        langMenuLabel: '切换语言'
      }
    },
    en: {
      label: 'English',
      lang: 'en-US',
      link: '/en/',
      description: 'Godot JavaScript GDExtension Guide & Class Reference',
      themeConfig: {
        nav: [
          { text: 'Guide', link: '/en/guide/quick-start' },
          { text: 'Reference', link: '/en/reference/' }
        ],
        sidebar: [{ text: 'Guide', items: enGuide }, ...enReference],
        outline: { level: [2, 3], label: 'On this page' },
        docFooter: { prev: 'Previous page', next: 'Next page' },
        sidebarMenuLabel: 'Menu',
        darkModeSwitchLabel: 'Appearance',
        returnToTopLabel: 'Return to top',
        langMenuLabel: 'Change language'
      }
    }
  },
  themeConfig: {
    search: {
      provider: 'local',
      options: {
        locales: {
          root: {
            translations: {
              button: { buttonText: '搜索文档', buttonAriaLabel: '搜索文档' },
              modal: { noResultsText: '没有结果', resetButtonTitle: '清除搜索' }
            }
          },
          en: {
            translations: {
              button: { buttonText: 'Search docs', buttonAriaLabel: 'Search docs' },
              modal: { noResultsText: 'No results found', resetButtonTitle: 'Clear search' }
            }
          }
        }
      }
    }
  }
})
